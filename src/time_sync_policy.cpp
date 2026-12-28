#include "time_sync_policy.h"

namespace questcam {
namespace {

// Wraparound-safe "now at or past deadline" check (millis-free here so the
// policy stays pure; callers pass their own monotonic clock).
bool reached(uint32_t nowMs, uint32_t deadlineMs) {
  return static_cast<int32_t>(nowMs - deadlineMs) >= 0;
}

}  // namespace

void BootTimeSyncPolicy::begin(bool enabled, uint32_t nowMs) {
  deadlineMs_ = nowMs + kBootSyncDeadlineMs;
  state_ = enabled ? BootSyncState::WaitingLink : BootSyncState::Disabled;
}

BootSyncState BootTimeSyncPolicy::update(BootLinkState link, uint32_t nowMs) {
  if (!active()) {
    return state_;
  }
  if (reached(nowMs, deadlineMs_)) {
    state_ = state_ == BootSyncState::WaitingNtp ? BootSyncState::NoNtp
                                                 : BootSyncState::NoLink;
    return state_;
  }
  switch (link) {
    case BootLinkState::Online:
      state_ = BootSyncState::WaitingNtp;
      break;
    case BootLinkState::Failed:
      state_ = state_ == BootSyncState::WaitingNtp ? BootSyncState::NoNtp
                                                   : BootSyncState::NoLink;
      break;
    case BootLinkState::Offline:
    case BootLinkState::Connecting:
      break;
  }
  return state_;
}

BootSyncState BootTimeSyncPolicy::markSynced() {
  if (active()) {
    state_ = BootSyncState::Synced;
  }
  return state_;
}

BootSyncState BootTimeSyncPolicy::markNtpFailed() {
  if (active()) {
    state_ = BootSyncState::NoNtp;
  }
  return state_;
}

const char* BootTimeSyncPolicy::stateName(BootSyncState state) {
  switch (state) {
    case BootSyncState::WaitingLink:
      return "waiting-link";
    case BootSyncState::WaitingNtp:
      return "waiting-ntp";
    case BootSyncState::Synced:
      return "synced";
    case BootSyncState::NoLink:
      return "no-link";
    case BootSyncState::NoNtp:
      return "no-ntp";
    default:
      return "disabled";
  }
}

const char* BootTimeSyncPolicy::linkName(BootLinkState link) {
  switch (link) {
    case BootLinkState::Connecting:
      return "connecting";
    case BootLinkState::Online:
      return "online";
    case BootLinkState::Failed:
      return "failed";
    default:
      return "offline";
  }
}

}  // namespace questcam
