#include "sleep_manager.h"

#include <Arduino.h>
#include <driver/rtc_io.h>

namespace {

constexpr uint32_t kReleaseWaitMaxMs = 5000;
constexpr uint32_t kReleaseDebounceMs = 30;

}  // namespace

void SleepManager::begin(gpio_num_t wakePin) {
  wakeCause_ = esp_sleep_get_wakeup_cause();
  // Return wakePin from RTC IO to the digital GPIO matrix before pinMode().
  rtc_gpio_deinit(wakePin);
}

const char* SleepManager::wakeCauseName() const {
  switch (wakeCause_) {
    case ESP_SLEEP_WAKEUP_EXT0:
      return "shutter";
    case ESP_SLEEP_WAKEUP_EXT1:
      return "ext1";
    case ESP_SLEEP_WAKEUP_TIMER:
      return "timer";
    case ESP_SLEEP_WAKEUP_TOUCHPAD:
      return "touch";
    case ESP_SLEEP_WAKEUP_ULP:
      return "ulp";
    default:
      return "cold";
  }
}

[[noreturn]] void SleepManager::enterDeepSleep(gpio_num_t wakePin) const {
  const int pin = static_cast<int>(wakePin);

  // If the button is still held (for example, when SLEEP was triggered from
  // Serial while holding the shutter), wait for release so active-low EXT0
  // does not wake the chip back up immediately.
  const uint32_t waitStartMs = millis();
  bool seenHigh = false;
  uint32_t highSinceMs = 0;
  while (static_cast<uint32_t>(millis() - waitStartMs) < kReleaseWaitMaxMs) {
    if (digitalRead(pin) == HIGH) {
      if (!seenHigh) {
        seenHigh = true;
        highSinceMs = millis();
      } else if (static_cast<uint32_t>(millis() - highSinceMs) >=
                 kReleaseDebounceMs) {
        break;
      }
    } else {
      seenHigh = false;
    }
    delay(5);
  }

  // Hand wakePin over to the RTC IO domain with its internal pull-up enabled
  // so it stays HIGH during deep sleep until the shutter shorts it to GND.
  rtc_gpio_init(wakePin);
  rtc_gpio_set_direction(wakePin, RTC_GPIO_MODE_INPUT_ONLY);
  rtc_gpio_pullup_en(wakePin);
  rtc_gpio_pulldown_dis(wakePin);

  esp_sleep_enable_ext0_wakeup(wakePin, 0);
  esp_deep_sleep_start();

  // Unreachable; keeps [[noreturn]] well-formed on all toolchains.
  for (;;) {
    delay(1000);
  }
}
