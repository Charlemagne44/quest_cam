#include "network_manager.h"

#include <ESPmDNS.h>
#include <esp_mac.h>
#include <esp_sntp.h>
#include <esp_wifi.h>

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "config.h"

namespace {

constexpr uint32_t kScanSettleMs = 600;
constexpr uint32_t kScanRetryDelayMs = 500;
constexpr uint8_t kScanMaxAttempts = 4;
constexpr uint32_t kConnectTimeoutMs = 8000;
constexpr uint8_t kConnectMaxAttempts = 2;
constexpr uint32_t kReconnectGraceMs = 5000;
constexpr uint32_t kReconnectGiveUpMs = 20000;
constexpr uint32_t kNtpTimeoutMs = 8000;
constexpr uint32_t kMinPlausibleEpoch = 1600000000U;  // 2020-09-13
constexpr uint8_t kReconnectStrikes = 3;

// SNTP runs on the lwIP task, so remember a verified sync in a volatile flag
// for the loop task. QuestClock writes the restored RTC/NVS epoch into the
// system clock at boot, which makes time(nullptr) plausible before NTP has
// answered; only this callback proves the epoch came from a time server.
volatile bool gNtpSynced = false;

void onNtpSync(struct timeval*) { gNtpSynced = true; }

bool elapsed(uint32_t since, uint32_t interval) {
  return static_cast<uint32_t>(millis() - since) >= interval;
}

// True once a future (or past) deadline has been reached. elapsed() cannot be
// used for deadlines: millis() - future underflows to a huge number.
bool reached(uint32_t atMs) {
  return static_cast<int32_t>(millis() - atMs) >= 0;
}

void copyString(char* destination, size_t capacity, const char* source) {
  if (destination == nullptr || capacity == 0) {
    return;
  }
  if (source == nullptr) {
    destination[0] = '\0';
    return;
  }
  size_t i = 0;
  while (source[i] != '\0' && i + 1 < capacity) {
    destination[i] = source[i];
    ++i;
  }
  destination[i] = '\0';
}

}  // namespace

bool QuestNetworkManager::begin(NetStore* store) {
  store_ = store;

  // We own credential persistence; keep the Arduino layer from writing its own
  // copy of every SSID into NVS.
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  // Default is WIFI_FAST_SCAN, which grabs the first SSID match and ignores
  // RSSI; WIFI_CONNECT_AP_BY_SIGNAL requires scanning all channels (important
  // on multi-node mesh networks with weak distant satellites).
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  WiFi.setSleep(false);
  WiFi.setHostname(QC_HOSTNAME);
  esp_wifi_set_country_code(QC_WIFI_COUNTRY, true);

  // Read the eFuse MAC directly: WiFi.macAddress() can return all zeros this
  // early in begin() before the radio has started, which yielded QuestCam-0000.
  uint8_t mac[6] = {0};
  if (esp_read_mac(mac, ESP_MAC_WIFI_STA) != ESP_OK) {
    WiFi.macAddress(mac);
  }
  snprintf(apSsid_, sizeof(apSsid_), "%s-%02X%02X", QC_AP_PREFIX, mac[4], mac[5]);
  snprintf(apPassword_, sizeof(apPassword_), "%s%04X", QC_AP_PASSWORD_PREFIX,
           static_cast<unsigned>((mac[4] << 8) | mac[5]));

  profiles_.clear();
  if (store_ != nullptr) {
    store_->begin();
    store_->load(profiles_);
  }

  Serial.printf("QuestNetworkManager: %u profiles, AP would be %s / %s\n",
                static_cast<unsigned>(profiles_.count()), apSsid_, apPassword_);

  if (profiles_.count() == 0) {
    recordFailure(NetFailure::NoProfiles, "");
    startAccessPoint();
  } else {
    startScan();
  }
  return true;
}

void QuestNetworkManager::tick() {
  if (pendingConnect_ && elapsed(pendingConnectAtMs_, 750)) {
    pendingConnect_ = false;
    beginConnect(pendingSsid_);
    return;
  }

  switch (status_.mode) {
    case NetMode::Scanning: {
      if (scanPending_) {
        if (!reached(scanPendingAtMs_)) {
          return;
        }
        scanPending_ = false;
        beginScanRadio();
        return;
      }

      const int16_t found = scanCount_;
      if (found <= 0) {
        onScanFailed();
        return;
      }

      questcam::VisibleNetwork visible[questcam::kMaxVisibleNetworks];
      size_t visibleCount = 0;
      for (int16_t i = 0; i < found && visibleCount < questcam::kMaxVisibleNetworks;
           ++i) {
        const String ssid = WiFi.SSID(i);
        if (ssid.length() == 0 || ssid.length() > questcam::kSsidMaxBytes) {
          continue;
        }
        questcam::VisibleNetwork& network = visible[visibleCount];
        copyString(network.ssid, sizeof(network.ssid), ssid.c_str());
        network.rssi = static_cast<int16_t>(WiFi.RSSI(i));
        network.authMode = static_cast<uint8_t>(WiFi.encryptionType(i));
        ++visibleCount;
      }
      WiFi.scanDelete();

      candidateCount_ = questcam::selectCandidates(
          profiles_, visible, visibleCount, candidates_,
          questcam::kMaxCandidates);
      candidateIndex_ = 0;
      Serial.printf("QuestNetworkManager: scan found %d, %u candidates\n", found,
                    static_cast<unsigned>(candidateCount_));

      if (candidateCount_ == 0) {
        recordFailure(NetFailure::NotInRange, "");
        startAccessPoint();
        return;
      }
      beginAttempt();
      return;
    }

    case NetMode::Connecting: {
      if (WiFi.status() == WL_CONNECTED) {
        onConnected();
        return;
      }
      if (!elapsed(attemptStartedMs_, kConnectTimeoutMs)) {
        return;
      }
      onAttemptFailed();
      return;
    }

    case NetMode::Online: {
      pollNtp();
      if (WiFi.status() == WL_CONNECTED) {
        lostSinceMs_ = 0;
        reconnectAttempted_ = false;
        status_.rssi = static_cast<int16_t>(WiFi.RSSI());
        return;
      }
      if (lostSinceMs_ == 0) {
        lostSinceMs_ = millis();
        reconnectAttempted_ = false;
        status_.failure = NetFailure::Lost;
        Serial.println(F("QuestNetworkManager: connection lost"));
      }
      if (!reconnectAttempted_ && elapsed(lostSinceMs_, kReconnectGraceMs)) {
        reconnectAttempted_ = true;
        WiFi.reconnect();
      }
      if (elapsed(lostSinceMs_, kReconnectGiveUpMs)) {
        lostSinceMs_ = 0;
        reconnectAttempted_ = false;
        ++reconnectStrikes_;
        if (reconnectStrikes_ >= kReconnectStrikes) {
          startAccessPoint();
        } else {
          startScan();
        }
      }
      return;
    }

    case NetMode::AccessPoint: {
      dns_.processNextRequest();
      return;
    }

    case NetMode::Boot:
    default:
      return;
  }
}

void QuestNetworkManager::startScan() {
  stopAccessPoint();

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);

  if (profiles_.count() == 0) {
    recordFailure(NetFailure::NoProfiles, "");
    startAccessPoint();
    return;
  }

  status_.mode = NetMode::Scanning;
  status_.apActive = false;
  scanStartedMs_ = millis();
  scanFailures_ = 0;
  attemptRetries_ = 0;
  reconnectAttempted_ = false;
  scanPending_ = true;
  scanPendingAtMs_ = millis() + kScanSettleMs;
  Serial.println(F("QuestNetworkManager: scanning"));
}

void QuestNetworkManager::beginScanRadio() {
  // Re-assert STA immediately before scanning: mode() retries esp_wifi_start
  // when the first attempt left the driver down, which is what a cold boot can
  // do. This is cheap when the driver is already up.
  WiFi.mode(WIFI_STA);
  WiFi.scanDelete();
  // Blocking scan (2-6 s). The async API can report a spurious "done with 0
  // results" while the radio settles; this is the same call /api/networks/scan
  // uses, and it is the reliable path on this core.
  scanCount_ = WiFi.scanNetworks(false, true);
  scanStartedMs_ = millis();
  Serial.printf("QuestNetworkManager: scan returned %d (mode=%d status=%d)\n",
                static_cast<int>(scanCount_), static_cast<int>(WiFi.getMode()),
                static_cast<int>(WiFi.status()));
  if (scanCount_ < 0) {
    onScanFailed();
  }
}

void QuestNetworkManager::onScanFailed() {
  WiFi.scanDelete();
  ++scanFailures_;
  if (scanFailures_ < kScanMaxAttempts) {
    Serial.printf("QuestNetworkManager: scan failed, retry %u/%u\n",
                  static_cast<unsigned>(scanFailures_),
                  static_cast<unsigned>(kScanMaxAttempts - 1));
    status_.mode = NetMode::Scanning;
    status_.apActive = false;
    scanPending_ = true;
    scanPendingAtMs_ = millis() + kScanRetryDelayMs;
    return;
  }
  recordFailure(NetFailure::NotInRange, "");
  startAccessPoint();
}

void QuestNetworkManager::beginAttempt() {
  if (candidateIndex_ >= candidateCount_) {
    startAccessPoint();
    return;
  }

  const questcam::NetworkCandidate& candidate = candidates_[candidateIndex_];
  status_.mode = NetMode::Connecting;
  ++status_.attempts;
  WiFi.disconnect(false, false);
  WiFi.begin(candidate.ssid, candidate.passphrase);
  attemptStartedMs_ = millis();
  Serial.printf("QuestNetworkManager: trying %s\n", candidate.ssid);
}

void QuestNetworkManager::onAttemptFailed() {
  const wl_status_t status = WiFi.status();
  NetFailure failure = NetFailure::Timeout;
  if (status == WL_NO_SSID_AVAIL) {
    failure = NetFailure::NotInRange;
  } else if (status == WL_CONNECT_FAILED) {
    failure = NetFailure::AuthFailed;
  }
  recordFailure(failure, candidates_[candidateIndex_].ssid);
  WiFi.disconnect(false, false);
  if (failure == NetFailure::Timeout &&
      attemptRetries_ + 1 < kConnectMaxAttempts) {
    ++attemptRetries_;
    Serial.printf("QuestNetworkManager: retrying %s (%u/%u)\n",
                  candidates_[candidateIndex_].ssid,
                  static_cast<unsigned>(attemptRetries_ + 1),
                  static_cast<unsigned>(kConnectMaxAttempts));
    beginAttempt();
    return;
  }
  attemptRetries_ = 0;
  ++candidateIndex_;
  beginAttempt();
}

void QuestNetworkManager::recordFailure(NetFailure failure, const char* ssid) {
  status_.failure = failure;
  copyString(status_.failureSsid, sizeof(status_.failureSsid), ssid);
  if (failure != NetFailure::None) {
    Serial.printf("QuestNetworkManager: failure %s (%s)\n", failureName(failure),
                  status_.failureSsid[0] ? status_.failureSsid : "-");
  }
}

void QuestNetworkManager::onConnected() {
  status_.mode = NetMode::Online;
  status_.apActive = false;
  status_.failure = NetFailure::None;
  status_.failureSsid[0] = '\0';
  reconnectStrikes_ = 0;
  attemptRetries_ = 0;
  lostSinceMs_ = 0;
  reconnectAttempted_ = false;

  const String ssid = WiFi.SSID();
  copyString(status_.ssid, sizeof(status_.ssid), ssid.c_str());
  const String ip = WiFi.localIP().toString();
  copyString(status_.ip, sizeof(status_.ip), ip.c_str());
  status_.rssi = static_cast<int16_t>(WiFi.RSSI());

  if (strcmp(profiles_.lastGood(), status_.ssid) != 0) {
    profiles_.setLastGood(status_.ssid);
    if (store_ != nullptr) {
      store_->save(profiles_);
    }
  }

  if (mdnsStarted_) {
    MDNS.end();
  }
  mdnsStarted_ = MDNS.begin(QC_HOSTNAME);
  if (mdnsStarted_) {
    MDNS.addService("http", "tcp", 80);
  }

  // configTime() also resets the process TZ to UTC, which would silently undo
  // the zone QuestClock applied at boot and stamp captures in UTC. SNTP only
  // needs UTC epochs, so put the previous zone straight back.
  const char* currentTz = getenv("TZ");
  const String previousTz = currentTz != nullptr ? currentTz : "";
  gNtpSynced = false;
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  sntp_set_time_sync_notification_cb(onNtpSync);
  if (previousTz.length() > 0) {
    setenv("TZ", previousTz.c_str(), 1);
    tzset();
  }
  ntpStartedMs_ = millis();
  ntpState_ = NtpState::Pending;

  Serial.printf("QuestNetworkManager: online %s at %s (%d dBm, ch %ld, %s)\n",
                status_.ssid, status_.ip, status_.rssi,
                static_cast<long>(WiFi.channel()),
                WiFi.BSSIDstr().c_str());
}

void QuestNetworkManager::pollNtp() {
  // Keep listening after a timeout too: a slow SNTP reply can still land and
  // upgrade the clock, but only a verified callback counts.
  if (ntpState_ != NtpState::Pending && ntpState_ != NtpState::Failed) {
    return;
  }
  if (gNtpSynced) {
    const time_t now = time(nullptr);
    if (now > static_cast<time_t>(kMinPlausibleEpoch)) {
      pendingEpoch_ = static_cast<uint32_t>(now);
      pendingEpochReady_ = true;
      ntpState_ = NtpState::Succeeded;
      Serial.printf("QuestNetworkManager: NTP epoch %lu\n",
                    static_cast<unsigned long>(pendingEpoch_));
      return;
    }
  }
  if (ntpState_ == NtpState::Pending &&
      elapsed(ntpStartedMs_, kNtpTimeoutMs)) {
    ntpState_ = NtpState::Failed;
    Serial.println(F("QuestNetworkManager: NTP unavailable"));
  }
}

void QuestNetworkManager::startAccessPoint() {
  if (status_.apActive) {
    return;
  }

  if (mdnsStarted_) {
    MDNS.end();
    mdnsStarted_ = false;
  }
  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_AP_STA);
  gNtpSynced = false;
  ntpState_ = NtpState::Idle;
  if (!WiFi.softAP(apSsid_, apPassword_)) {
    Serial.println(F("QuestNetworkManager: softAP failed"));
  }
  dns_.start(53, "*", WiFi.softAPIP());

  status_.mode = NetMode::AccessPoint;
  status_.apActive = true;
  copyString(status_.ssid, sizeof(status_.ssid), apSsid_);
  const String ip = WiFi.softAPIP().toString();
  copyString(status_.ip, sizeof(status_.ip), ip.c_str());
  status_.rssi = 0;

  Serial.printf("QuestNetworkManager: AP %s / %s at %s\n", apSsid_, apPassword_,
                status_.ip);
}

void QuestNetworkManager::stopAccessPoint() {
  if (!status_.apActive) {
    return;
  }
  dns_.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  status_.apActive = false;
}

void QuestNetworkManager::shutdown() {
  if (status_.apActive) {
    dns_.stop();
    WiFi.softAPdisconnect(true);
    status_.apActive = false;
  }
  if (mdnsStarted_) {
    MDNS.end();
    mdnsStarted_ = false;
  }
  WiFi.scanDelete();
  WiFi.disconnect(true, false);
  WiFi.mode(WIFI_OFF);
  esp_wifi_stop();

  pendingConnect_ = false;
  scanPending_ = false;
  gNtpSynced = false;
  ntpState_ = NtpState::Idle;
  attemptRetries_ = 0;
  reconnectAttempted_ = false;
  status_.mode = NetMode::Boot;
  status_.ip[0] = '\0';
  status_.rssi = 0;
}

bool QuestNetworkManager::consumePendingEpoch(uint32_t& epoch) {
  if (!pendingEpochReady_) {
    return false;
  }
  epoch = pendingEpoch_;
  pendingEpoch_ = 0;
  pendingEpochReady_ = false;
  return true;
}

bool QuestNetworkManager::addProfile(const char* ssid, const char* passphrase,
                                bool hidden) {
  if (!profiles_.add(ssid, passphrase, hidden)) {
    return false;
  }
  if (store_ != nullptr) {
    store_->save(profiles_);
  }
  Serial.printf("QuestNetworkManager: saved profile %s\n", ssid);
  return true;
}

bool QuestNetworkManager::removeProfile(const char* ssid) {
  if (!profiles_.remove(ssid)) {
    return false;
  }
  if (store_ != nullptr) {
    store_->save(profiles_);
  }
  return true;
}

bool QuestNetworkManager::reorderProfiles(const char* const* ssids, size_t count) {
  if (!profiles_.reorder(ssids, count)) {
    return false;
  }
  if (store_ != nullptr) {
    store_->save(profiles_);
  }
  return true;
}

bool QuestNetworkManager::forgetProfiles() {
  profiles_.clear();
  if (store_ != nullptr) {
    store_->save(profiles_);
  }
  return true;
}

bool QuestNetworkManager::connectTo(const char* ssid) {
  const questcam::WifiProfile* profile = profiles_.find(ssid);
  if (profile == nullptr) {
    return false;
  }
  copyString(pendingSsid_, sizeof(pendingSsid_), profile->ssid);
  pendingConnect_ = true;
  pendingConnectAtMs_ = millis();
  status_.failure = NetFailure::None;
  Serial.printf("QuestNetworkManager: queued connect to %s\n", pendingSsid_);
  return true;
}

void QuestNetworkManager::beginConnect(const char* ssid) {
  const questcam::WifiProfile* profile = profiles_.find(ssid);
  if (profile == nullptr) {
    return;
  }

  stopAccessPoint();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);

  candidateCount_ = 1;
  candidateIndex_ = 0;
  attemptRetries_ = 0;
  copyString(candidates_[0].ssid, sizeof(candidates_[0].ssid), profile->ssid);
  copyString(candidates_[0].passphrase, sizeof(candidates_[0].passphrase),
             profile->passphrase);
  candidates_[0].priority = profile->priority;
  candidates_[0].hidden = profile->hidden;

  beginAttempt();
}

bool QuestNetworkManager::retryNow() {
  stopAccessPoint();
  startScan();
  return true;
}

bool QuestNetworkManager::forceAccessPoint() {
  pendingConnect_ = false;
  scanPending_ = false;
  gNtpSynced = false;
  ntpState_ = NtpState::Idle;
  startAccessPoint();
  return status_.apActive;
}

size_t QuestNetworkManager::scanNow(questcam::VisibleNetwork* out, size_t max) {
  if (out == nullptr || max == 0) {
    return 0;
  }

  const bool wasAccessPoint = status_.apActive;
  if (wasAccessPoint) {
    WiFi.mode(WIFI_AP_STA);
  }

  const int16_t found = WiFi.scanNetworks(false, true);
  size_t count = 0;
  if (found > 0) {
    for (int16_t i = 0; i < found && count < max; ++i) {
      const String ssid = WiFi.SSID(i);
      if (ssid.length() == 0 || ssid.length() > questcam::kSsidMaxBytes) {
        continue;
      }
      copyString(out[count].ssid, sizeof(out[count].ssid), ssid.c_str());
      out[count].rssi = static_cast<int16_t>(WiFi.RSSI(i));
      out[count].authMode = static_cast<uint8_t>(WiFi.encryptionType(i));
      ++count;
    }
  }
  WiFi.scanDelete();

  if (wasAccessPoint) {
    WiFi.mode(WIFI_AP_STA);
  }
  return count;
}

const char* QuestNetworkManager::modeName(NetMode mode) {
  switch (mode) {
    case NetMode::Scanning:
      return "scanning";
    case NetMode::Connecting:
      return "connecting";
    case NetMode::Online:
      return "online";
    case NetMode::AccessPoint:
      return "ap";
    default:
      return "boot";
  }
}

const char* QuestNetworkManager::failureName(NetFailure failure) {
  switch (failure) {
    case NetFailure::NoProfiles:
      return "no-profiles";
    case NetFailure::NotInRange:
      return "not-in-range";
    case NetFailure::AuthFailed:
      return "auth-failed";
    case NetFailure::Timeout:
      return "timeout";
    case NetFailure::Lost:
      return "lost";
    default:
      return "none";
  }
}
