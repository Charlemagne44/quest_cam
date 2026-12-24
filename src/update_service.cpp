#include "update_service.h"

#include <HTTPClient.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_attr.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include <stdio.h>
#include <string.h>

#include "config.h"

namespace {

// Survives a panic reboot so a crashed HTTPS check does not immediately
// start again and keep the camera unreachable.
constexpr uint32_t kCheckGuardMagic = 0x51435550;  // 'QCUP'
RTC_NOINIT_ATTR uint32_t s_checkGuard;
RTC_NOINIT_ATTR uint32_t s_checkGuardInv;

bool checkGuardArmed() {
  return s_checkGuard == kCheckGuardMagic &&
         s_checkGuardInv == ~kCheckGuardMagic;
}

void armCheckGuard() {
  s_checkGuard = kCheckGuardMagic;
  s_checkGuardInv = ~kCheckGuardMagic;
}

void disarmCheckGuard() {
  s_checkGuard = 0;
  s_checkGuardInv = 0;
}

struct CheckGuard {
  CheckGuard() { armCheckGuard(); }
  ~CheckGuard() { disarmCheckGuard(); }
};

bool isHttpsUrl(const char* url) {
  return url != nullptr && strncmp(url, "https://", 8) == 0;
}

bool hexNibble(char c, uint8_t& out) {
  if (c >= '0' && c <= '9') {
    out = static_cast<uint8_t>(c - '0');
    return true;
  }
  if (c >= 'a' && c <= 'f') {
    out = static_cast<uint8_t>(c - 'a' + 10);
    return true;
  }
  if (c >= 'A' && c <= 'F') {
    out = static_cast<uint8_t>(c - 'A' + 10);
    return true;
  }
  return false;
}

bool parseSha256Hex(const char* hex, uint8_t out[32]) {
  if (!questcam::isValidSha256Hex(hex)) {
    return false;
  }
  for (size_t i = 0; i < 32; ++i) {
    uint8_t hi = 0;
    uint8_t lo = 0;
    if (!hexNibble(hex[i * 2], hi) || !hexNibble(hex[i * 2 + 1], lo)) {
      return false;
    }
    out[i] = static_cast<uint8_t>((hi << 4) | lo);
  }
  return true;
}

void digestToHex(const uint8_t digest[32], char out[65]) {
  static const char* kHex = "0123456789abcdef";
  for (size_t i = 0; i < 32; ++i) {
    out[i * 2] = kHex[(digest[i] >> 4) & 0x0f];
    out[i * 2 + 1] = kHex[digest[i] & 0x0f];
  }
  out[64] = '\0';
}

// HTTPS bodies cannot use NetworkClient::readBytes(). WiFiClientSecure::read()
// returns -1 when no decrypted bytes are ready yet, and the inherited
// readBytes() treats that as a fatal error instead of waiting. The production
// update host is HTTPS, so a normal TLS gap aborted installs as "download
// stalled". Poll available() and read decrypted bytes, allowing idle gaps up
// to timeoutMs.
int readAvailableBytes(WiFiClient* stream, uint8_t* buffer, size_t want,
                       uint32_t timeoutMs) {
  if (stream == nullptr || buffer == nullptr || want == 0) {
    return -1;
  }

  const uint32_t started = millis();
  while (true) {
    const int avail = stream->available();
    if (avail < 0) {
      return -1;
    }
    if (avail > 0) {
      size_t chunk = want;
      if (static_cast<size_t>(avail) < chunk) {
        chunk = static_cast<size_t>(avail);
      }
      const int got = stream->read(buffer, chunk);
      if (got > 0) {
        return got;
      }
    } else if (!stream->connected()) {
      return -1;
    }

    if (millis() - started >= timeoutMs) {
      return 0;
    }
    delay(1);
  }
}

}  // namespace

void UpdateService::begin(UpdateStore* store, AppState* app, DisplayView* display,
                          void (*noteActivity)()) {
  store_ = store;
  app_ = app;
  display_ = display;
  noteActivity_ = noteActivity;
  lastError_[0] = '\0';
  reloadUrl();
  if (checkGuardArmed()) {
    disarmCheckGuard();
    skipAutoCheck_ = true;
    setError("previous update check crashed");
  }
  // A prior OTA may still be pending verification; mark this boot good so
  // future rollback-enabled images can fall back if they fail to start.
  esp_ota_mark_app_valid_cancel_rollback();
}

const char* UpdateService::stateName() const {
  switch (state_) {
    case UpdateState::Idle:
      return "idle";
    case UpdateState::Checking:
      return "checking";
    case UpdateState::Available:
      return "available";
    case UpdateState::Applying:
      return "applying";
    case UpdateState::Error:
      return "error";
  }
  return "idle";
}

void UpdateService::reloadUrl() {
  url_[0] = '\0';
  if (store_ != nullptr) {
    store_->loadUrl(url_, sizeof(url_));
  }
}

bool UpdateService::setUrl(const char* url) {
  if (store_ == nullptr || !store_->saveUrl(url)) {
    return false;
  }
  reloadUrl();
  // Clearing or changing the source drops a stale Available result.
  if (state_ == UpdateState::Available || state_ == UpdateState::Error) {
    setState(UpdateState::Idle);
    lastError_[0] = '\0';
    memset(&pending_, 0, sizeof(pending_));
  }
  return true;
}

void UpdateService::setState(UpdateState state) { state_ = state; }

void UpdateService::setError(const char* message) {
  snprintf(lastError_, sizeof(lastError_), "%s",
           message != nullptr ? message : "update failed");
  setState(UpdateState::Error);
  Serial.printf("Update: error — %s\n", lastError_);
  if (app_ != nullptr) {
    app_->endUpdating();
    app_->notify("Update failed", lastError_, 4000);
  }
}

void UpdateService::onStaOnline() {
  if (skipAutoCheck_) {
    skipAutoCheck_ = false;
    Serial.println(F("Update: skipping automatic check after a crash"));
    return;
  }
  if (url_[0] == '\0' || busy()) {
    return;
  }
  Serial.println(F("Update: STA online — checking for firmware"));
  checkNow();
}

bool UpdateService::fetchText(const char* url, String& body, int& httpCode) {
  body = "";
  httpCode = 0;
  if (url == nullptr || url[0] == '\0') {
    return false;
  }
  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  // HTTPClient stores a pointer to the client and calls stop() from its
  // destructor. Declare the clients first so they outlive HTTPClient.
  WiFiClient plain;
  WiFiClientSecure secure;
  HTTPClient http;
  http.setConnectTimeout(8000);
  http.setTimeout(15000);
  http.setReuse(false);

  if (isHttpsUrl(url)) {
    secure.setInsecure();
    if (!http.begin(secure, url)) {
      return false;
    }
  } else {
    if (!http.begin(plain, url)) {
      return false;
    }
  }

  httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    http.end();
    return false;
  }
  body = http.getString();
  http.end();
  return true;
}

bool UpdateService::checkNow() { return checkFromBase(url_); }

bool UpdateService::checkUrl(const char* url) {
  char normalized[questcam::kUpdateUrlMax + 1];
  if (!questcam::normalizeBaseUrl(url, normalized, sizeof(normalized))) {
    setError("bad update URL");
    return false;
  }
  return checkFromBase(normalized);
}

bool UpdateService::checkFromBase(const char* baseUrl) {
  if (busy()) {
    return false;
  }
  if (baseUrl == nullptr || baseUrl[0] == '\0') {
    setError("no update URL configured");
    return false;
  }
  if (WiFi.status() != WL_CONNECTED) {
    setError("Wi-Fi not connected");
    return false;
  }

  CheckGuard guard;
  setState(UpdateState::Checking);
  lastError_[0] = '\0';
  memset(&pending_, 0, sizeof(pending_));
  if (noteActivity_ != nullptr) {
    noteActivity_();
  }
  if (app_ != nullptr) {
    app_->beginUpdating();
  }
  if (display_ != nullptr) {
    display_->showStatus("Checking", "for update");
  }

  char manifestUrl[questcam::kUpdateUrlMax + 1];
  if (!questcam::manifestUrlFromBase(baseUrl, manifestUrl, sizeof(manifestUrl))) {
    setError("bad update URL");
    return false;
  }

  Serial.printf("Update: GET %s\n", manifestUrl);
  String body;
  int httpCode = 0;
  if (!fetchText(manifestUrl, body, httpCode)) {
    char message[64];
    if (httpCode > 0) {
      snprintf(message, sizeof(message), "manifest HTTP %d", httpCode);
    } else {
      snprintf(message, sizeof(message), "manifest fetch failed");
    }
    setError(message);
    return false;
  }

  questcam::UpdateManifest manifest;
  if (!questcam::parseManifestJson(body.c_str(), body.length(), baseUrl,
                                   manifest)) {
    setError("bad manifest");
    return false;
  }

  if (!questcam::isNewerBuild(manifest.build, QC_FW_BUILD)) {
    Serial.printf("Update: up to date (local %lu, remote %lu)\n",
                  static_cast<unsigned long>(QC_FW_BUILD),
                  static_cast<unsigned long>(manifest.build));
    setState(UpdateState::Idle);
    if (app_ != nullptr) {
      app_->endUpdating();
      app_->notify("Firmware", "Up to date", 2500);
    }
    return true;
  }

  pending_ = manifest;
  setState(UpdateState::Available);
  Serial.printf("Update: available %s build %lu (%lu bytes)\n", pending_.version,
                static_cast<unsigned long>(pending_.build),
                static_cast<unsigned long>(pending_.size));
  if (app_ != nullptr) {
    app_->endUpdating();
    app_->notify("Update available", pending_.version, 4000);
  }
  return true;
}

bool UpdateService::downloadAndFlash(const questcam::UpdateManifest& manifest) {
  if (WiFi.status() != WL_CONNECTED) {
    setError("Wi-Fi not connected");
    return false;
  }

  uint8_t expected[32];
  if (!parseSha256Hex(manifest.sha256, expected)) {
    setError("bad sha256");
    return false;
  }

  // Same lifetime rule as fetchText(): HTTPClient must die before the client.
  WiFiClient plain;
  WiFiClientSecure secure;
  HTTPClient http;
  http.setConnectTimeout(8000);
  http.setTimeout(30000);
  http.setReuse(false);

  if (isHttpsUrl(manifest.url)) {
    secure.setInsecure();
    if (!http.begin(secure, manifest.url)) {
      setError("bin begin failed");
      return false;
    }
  } else {
    if (!http.begin(plain, manifest.url)) {
      setError("bin begin failed");
      return false;
    }
  }

  const int httpCode = http.GET();
  if (httpCode != HTTP_CODE_OK) {
    http.end();
    char message[64];
    snprintf(message, sizeof(message), "bin HTTP %d", httpCode);
    setError(message);
    return false;
  }

  const int contentLength = http.getSize();
  if (contentLength > 0 &&
      static_cast<uint32_t>(contentLength) != manifest.size) {
    http.end();
    setError("size mismatch");
    return false;
  }

  WiFiClient* stream = http.getStreamPtr();
  if (stream == nullptr) {
    http.end();
    setError("no stream");
    return false;
  }

  if (!Update.begin(manifest.size)) {
    http.end();
    setError("OTA begin failed");
    return false;
  }

  mbedtls_sha256_context sha;
  mbedtls_sha256_init(&sha);
  mbedtls_sha256_starts(&sha, 0);

  uint8_t buffer[1024];
  uint32_t written = 0;
  uint8_t lastPercent = 255;
  while (written < manifest.size) {
    if (noteActivity_ != nullptr) {
      noteActivity_();
    }
    size_t want = sizeof(buffer);
    const uint32_t remaining = manifest.size - written;
    if (want > remaining) {
      want = remaining;
    }
    const int got = readAvailableBytes(stream, buffer, want, 30000);
    if (got <= 0) {
      Update.abort();
      mbedtls_sha256_free(&sha);
      http.end();
      setError("download stalled");
      return false;
    }
    if (Update.write(buffer, static_cast<size_t>(got)) !=
        static_cast<size_t>(got)) {
      Update.abort();
      mbedtls_sha256_free(&sha);
      http.end();
      setError("OTA write failed");
      return false;
    }
    mbedtls_sha256_update(&sha, buffer, static_cast<size_t>(got));
    written += static_cast<uint32_t>(got);

    const uint8_t percent =
        static_cast<uint8_t>((written * 100UL) / manifest.size);
    if (percent != lastPercent && display_ != nullptr) {
      lastPercent = percent;
      char line2[16];
      snprintf(line2, sizeof(line2), "%u%%", percent);
      display_->showStatus("Updating", line2);
    }
  }

  uint8_t digest[32];
  mbedtls_sha256_finish(&sha, digest);
  mbedtls_sha256_free(&sha);
  http.end();

  if (memcmp(digest, expected, sizeof(digest)) != 0) {
    char actualHex[65];
    digestToHex(digest, actualHex);
    Serial.printf("Update: sha256 mismatch got %s want %s\n", actualHex,
                  manifest.sha256);
    Update.abort();
    setError("sha256 mismatch");
    return false;
  }

  if (!Update.end(true)) {
    setError("OTA finalize failed");
    return false;
  }
  return true;
}

bool UpdateService::apply() {
  if (state_ != UpdateState::Available) {
    return false;
  }
  if (WiFi.status() != WL_CONNECTED) {
    setError("Wi-Fi not connected");
    return false;
  }

  CheckGuard guard;
  setState(UpdateState::Applying);
  lastError_[0] = '\0';
  if (noteActivity_ != nullptr) {
    noteActivity_();
  }
  if (app_ != nullptr) {
    app_->beginUpdating();
  }
  if (display_ != nullptr) {
    display_->showStatus("Updating", "0%");
  }

  Serial.printf("Update: applying %s from %s\n", pending_.version, pending_.url);
  if (!downloadAndFlash(pending_)) {
    return false;
  }

  Serial.println(F("Update: success — rebooting"));
  disarmCheckGuard();
  if (display_ != nullptr) {
    display_->showStatus("Update done", "Rebooting...");
  }
  delay(500);
  ESP.restart();
  return true;  // not reached
}
