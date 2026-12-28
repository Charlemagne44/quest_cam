#pragma once

#include <stdint.h>

// Boot-time network time-sync policy.
//
// The camera restores its wall clock from the RTC / virtual date immediately
// at boot so today's quest can be shown without waiting for the radio. When at
// least one Wi-Fi profile is saved, this policy runs one bounded NTP attempt:
// wait for a saved network to associate, wait for a verified NTP response, and
// apply it. The RTC is therefore the offline cache/fallback, not the authority
// whenever a network is reachable.
//
// The policy is pure (no Arduino / Wi-Fi / SNTP calls) so its state machine can
// be unit-tested on the host. main.cpp feeds it the link state and NTP results
// each tick.

namespace questcam {

// Coarse link state derived from QuestNetworkManager::status().mode.
enum class BootLinkState : uint8_t {
  Offline = 0,     // radio not started yet
  Connecting = 1,  // scanning or associating
  Online = 2,      // STA associated; the NTP request is in flight
  Failed = 3,      // no saved network came online (e.g. AP fallback)
};

enum class BootSyncState : uint8_t {
  Disabled = 0,     // no saved networks; keep the restored clock
  WaitingLink = 1,  // waiting for a saved network to connect
  WaitingNtp = 2,   // link online; waiting for a verified NTP response
  Synced = 3,       // verified NTP time applied to the clock
  NoLink = 4,       // gave up: no saved network connected
  NoNtp = 5,        // gave up: link connected but NTP did not answer
};

// Total budget from begin() for the link + NTP handshake to complete. Kept
// above the scan/connect timeouts plus kNtpTimeoutMs in QuestNetworkManager.
constexpr uint32_t kBootSyncDeadlineMs = 30000;

class BootTimeSyncPolicy {
 public:
  // enabled should be true when at least one Wi-Fi profile is saved.
  void begin(bool enabled, uint32_t nowMs);

  BootSyncState state() const { return state_; }
  bool active() const {
    return state_ == BootSyncState::WaitingLink ||
           state_ == BootSyncState::WaitingNtp;
  }
  bool synced() const { return state_ == BootSyncState::Synced; }
  bool finished() const { return !active(); }
  uint32_t deadlineMs() const { return deadlineMs_; }

  // Advances WaitingLink -> WaitingNtp once the link is online, fails fast
  // when the network layer gives up, and enforces the overall deadline.
  BootSyncState update(BootLinkState link, uint32_t nowMs);

  // Terminal outcomes reported by the caller after compiling the clock.
  // No-ops once the policy has finished or was disabled.
  BootSyncState markSynced();
  BootSyncState markNtpFailed();

  static const char* stateName(BootSyncState state);
  static const char* linkName(BootLinkState link);

 private:
  BootSyncState state_ = BootSyncState::Disabled;
  uint32_t deadlineMs_ = 0;
};

}  // namespace questcam
