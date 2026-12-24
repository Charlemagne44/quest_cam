#pragma once

#include <driver/gpio.h>
#include <esp_sleep.h>

// ESP32-S3 deep sleep and EXT0 wake controller for the active-low shutter
// button (D0 / GPIO1).

class SleepManager {
 public:
  // Inspects the wake cause and releases wakePin from the RTC IO domain so
  // normal digital pinMode(INPUT_PULLUP) works after deep sleep.
  void begin(gpio_num_t wakePin);

  esp_sleep_wakeup_cause_t wakeCause() const { return wakeCause_; }
  bool wokeFromShutter() const { return wakeCause_ == ESP_SLEEP_WAKEUP_EXT0; }
  bool wokeFromDeepSleep() const {
    return wakeCause_ != ESP_SLEEP_WAKEUP_UNDEFINED;
  }
  const char* wakeCauseName() const;

  // Waits for the shutter button to be released, enables the internal RTC
  // pull-up on wakePin, arms EXT0 low-level wake, and enters deep sleep.
  // Never returns.
  [[noreturn]] void enterDeepSleep(gpio_num_t wakePin) const;

 private:
  esp_sleep_wakeup_cause_t wakeCause_ = ESP_SLEEP_WAKEUP_UNDEFINED;
};
