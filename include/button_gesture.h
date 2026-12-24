#pragma once

#include <stdint.h>

// Debounced short-press / long-press / very-long-press detector for the shutter
// button. Pure logic with no Arduino dependency, so the native test env
// compiles it.
//
// A press is reported on *release* when it was short, and the moment the hold
// time is reached for long and very-long holds. The release that follows a long
// or very-long press is swallowed, so one physical press is never both. All
// time arithmetic is unsigned, so millis() wraparound is harmless.

namespace questcam {

enum class ButtonEvent : uint8_t {
  None = 0,
  Short,     // released before the hold time
  Long,      // still held at the hold time
  VeryLong,  // still held at the very-long hold time (0 disables)
};

class ButtonGesture {
 public:
  static constexpr uint32_t kDefaultDebounceMs = 25;
  static constexpr uint32_t kDefaultHoldMs = 2000;
  static constexpr uint32_t kDefaultVeryLongHoldMs = 5000;

  explicit ButtonGesture(uint32_t debounceMs = kDefaultDebounceMs,
                         uint32_t holdMs = kDefaultHoldMs,
                         uint32_t veryLongHoldMs = kDefaultVeryLongHoldMs)
      : debounceMs_(debounceMs),
        holdMs_(holdMs),
        veryLongHoldMs_(veryLongHoldMs) {}

  // Seeds the state from the first sample. A button already held at boot is
  // treated as consumed, so releasing it later does not fire a Short.
  void begin(bool pressed, uint32_t nowMs) {
    raw_ = pressed;
    stable_ = pressed;
    rawChangedAt_ = nowMs;
    pressedAt_ = nowMs;
    longFired_ = pressed;
    veryLongFired_ = pressed;
  }

  // `pressed` is the raw level (true = button down). Call on every loop pass.
  ButtonEvent update(bool pressed, uint32_t nowMs) {
    if (pressed != raw_) {
      raw_ = pressed;
      rawChangedAt_ = nowMs;
    }

    if (raw_ != stable_ && nowMs - rawChangedAt_ >= debounceMs_) {
      stable_ = raw_;
      if (stable_) {
        pressedAt_ = nowMs;
        longFired_ = false;
        veryLongFired_ = false;
        return ButtonEvent::None;
      }
      const bool wasLong = longFired_ || veryLongFired_;
      longFired_ = false;
      veryLongFired_ = false;
      return wasLong ? ButtonEvent::None : ButtonEvent::Short;
    }

    if (stable_) {
      const uint32_t heldMs = nowMs - pressedAt_;
      if (veryLongHoldMs_ > 0 && !veryLongFired_ && heldMs >= veryLongHoldMs_) {
        longFired_ = true;
        veryLongFired_ = true;
        return ButtonEvent::VeryLong;
      }
      if (!longFired_ && heldMs >= holdMs_) {
        longFired_ = true;
        return ButtonEvent::Long;
      }
    }
    return ButtonEvent::None;
  }

  bool held() const { return stable_; }

 private:
  uint32_t debounceMs_;
  uint32_t holdMs_;
  uint32_t veryLongHoldMs_;
  bool raw_ = false;
  bool stable_ = false;
  bool longFired_ = false;
  bool veryLongFired_ = false;
  uint32_t rawChangedAt_ = 0;
  uint32_t pressedAt_ = 0;
};

}  // namespace questcam
