#pragma once

#include <Arduino.h>
#include <DNSServer.h>
#include <WiFi.h>
#include <stddef.h>
#include <stdint.h>

#include "net_profiles.h"
#include "net_select.h"
#include "net_store.h"

// Non-blocking Wi-Fi state machine.
//
// The camera is always a client. It scans once, intersects the scan with the
// stored profiles, tries up to three candidates with a per-attempt timeout, and
// only then opens its own access point. Everything runs from tick() so the
// shutter, OLED, and HTTP server keep working during a connect attempt.

enum class NetMode : uint8_t {
  Boot,
  Scanning,
  Connecting,
  Online,
  AccessPoint,
};

enum class NetFailure : uint8_t {
  None,
  NoProfiles,
  NotInRange,
  AuthFailed,
  Timeout,
  Lost,
};

// State of the NTP request for the current STA association. A verified SNTP
// notification (not merely a plausible system clock) moves Pending -> Succeeded.
enum class NtpState : uint8_t {
  Idle = 0,
  Pending = 1,
  Succeeded = 2,
  Failed = 3,
};

struct NetworkStatus {
  NetMode mode = NetMode::Boot;
  char ssid[questcam::kSsidMaxBytes + 1] = {0};
  char ip[16] = {0};
  int16_t rssi = 0;
  bool apActive = false;
  NetFailure failure = NetFailure::None;
  char failureSsid[questcam::kSsidMaxBytes + 1] = {0};
  uint8_t attempts = 0;
};

// Named QuestNetworkManager, not NetworkManager: arduino-esp32 3.x ships a
// global ::NetworkManager (pulled in by WebServer.h), and a second definition
// in the global namespace is a compile error.
class QuestNetworkManager {
 public:
  bool begin(NetStore* store);
  void tick();
  // Stops DNS, mDNS, AP, and the Wi-Fi radio cleanly before deep sleep.
  void shutdown();

  const NetworkStatus& status() const { return status_; }
  const questcam::NetProfiles& profiles() const { return profiles_; }
  const char* apSsid() const { return apSsid_; }
  const char* apPassword() const { return apPassword_; }
  bool connected() const { return status_.mode == NetMode::Online; }
  bool apActive() const { return status_.apActive; }

  // NTP result, handed to the loop task so only one task writes NVS.
  bool consumePendingEpoch(uint32_t& epoch);
  NtpState ntpState() const { return ntpState_; }

  // Profile management (persists on success).
  bool addProfile(const char* ssid, const char* passphrase, bool hidden);
  bool removeProfile(const char* ssid);
  bool reorderProfiles(const char* const* ssids, size_t count);
  bool forgetProfiles();

  // Actions from the UI or serial console.
  // Queues a switch to `ssid` and returns immediately, so the HTTP response is
  // flushed before the access point (if any) goes away.
  bool connectTo(const char* ssid);
  bool retryNow();
  // Opens the SoftAP immediately without touching saved profiles. Use
  // retryNow() (serial `NET RETRY`) to leave it and scan saved networks again.
  bool forceAccessPoint();

  // Blocking scan (2-3 s) used by /api/networks/scan. Works in AP mode by
  // keeping the access point up in AP+STA while it scans.
  size_t scanNow(questcam::VisibleNetwork* out, size_t max);

  static const char* modeName(NetMode mode);
  static const char* failureName(NetFailure failure);

 private:
  void startScan();
  void beginScanRadio();
  void onScanFailed();
  void beginConnect(const char* ssid);
  void startAccessPoint();
  void stopAccessPoint();
  void beginAttempt();
  void onConnected();
  void onAttemptFailed();
  void recordFailure(NetFailure failure, const char* ssid);
  void pollNtp();

  NetStore* store_ = nullptr;
  questcam::NetProfiles profiles_;
  questcam::NetworkCandidate candidates_[questcam::kMaxCandidates];
  size_t candidateCount_ = 0;
  size_t candidateIndex_ = 0;

  NetworkStatus status_;
  char apSsid_[questcam::kSsidMaxBytes + 1] = {0};
  char apPassword_[16] = {0};

  DNSServer dns_;
  uint32_t scanStartedMs_ = 0;
  int16_t scanCount_ = 0;
  uint32_t scanPendingAtMs_ = 0;
  bool scanPending_ = false;
  uint8_t scanFailures_ = 0;
  uint8_t attemptRetries_ = 0;
  uint32_t attemptStartedMs_ = 0;
  uint32_t lostSinceMs_ = 0;
  bool reconnectAttempted_ = false;
  uint32_t ntpStartedMs_ = 0;
  uint32_t pendingConnectAtMs_ = 0;
  char pendingSsid_[questcam::kSsidMaxBytes + 1] = {0};
  bool pendingConnect_ = false;
  uint32_t pendingEpoch_ = 0;
  bool pendingEpochReady_ = false;
  NtpState ntpState_ = NtpState::Idle;
  bool mdnsStarted_ = false;
  uint8_t reconnectStrikes_ = 0;
};
