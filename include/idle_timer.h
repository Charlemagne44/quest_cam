#pragma once

#include <stdint.h>

// Wraparound-safe inactivity timer for deep sleep. Pure logic with no Arduino
// dependency, so the native test env compiles and verifies it directly.

namespace questcam {

class IdleTimer {
 public:
  static constexpr uint32_t kDefaultTimeoutMs = 5UL * 60UL * 1000UL;

  void begin(uint32_t nowMs, uint32_t timeoutMs = kDefaultTimeoutMs) {
    lastActivityMs_ = nowMs;
    timeoutMs_ = timeoutMs;
    enabled_ = true;
  }

  void noteActivity(uint32_t nowMs) { lastActivityMs_ = nowMs; }

  void setTimeoutMs(uint32_t timeoutMs) { timeoutMs_ = timeoutMs; }
  uint32_t timeoutMs() const { return timeoutMs_; }

  void setEnabled(bool enabled) { enabled_ = enabled; }
  bool enabled() const { return enabled_; }

  // Returns true once at least timeoutMs_ have elapsed since the last activity
  // while the timer is enabled and no blocking work is in flight. A zero
  // timeout disables automatic expiry.
  bool isExpired(uint32_t nowMs, bool busy) const {
    if (!enabled_ || busy || timeoutMs_ == 0) {
      return false;
    }
    return static_cast<uint32_t>(nowMs - lastActivityMs_) >= timeoutMs_;
  }

  uint32_t elapsedMs(uint32_t nowMs) const {
    return static_cast<uint32_t>(nowMs - lastActivityMs_);
  }

  uint32_t remainingMs(uint32_t nowMs) const {
    if (!enabled_ || timeoutMs_ == 0) {
      return timeoutMs_;
    }
    const uint32_t elapsed = elapsedMs(nowMs);
    return elapsed >= timeoutMs_ ? 0U : (timeoutMs_ - elapsed);
  }

 private:
  uint32_t lastActivityMs_ = 0;
  uint32_t timeoutMs_ = kDefaultTimeoutMs;
  bool enabled_ = true;
};

}  // namespace questcam
