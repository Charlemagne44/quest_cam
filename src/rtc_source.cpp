#include "rtc_source.h"

#include <Arduino.h>
#include <RTClib.h>
#include <Wire.h>

namespace {

RTC_PCF8523 gPcf8523;

}  // namespace

bool Pcf8523Rtc::begin() {
  available_ = gPcf8523.begin(&Wire);
  if (!available_) {
    Serial.println(F("Pcf8523Rtc: not found at 0x68 — using internal RTC/NVS"));
    return false;
  }

  const bool lost = !gPcf8523.initialized() || gPcf8523.lostPower();
  if (!lost) {
    gPcf8523.start();
  }
  Serial.printf("Pcf8523Rtc: online at 0x68 (lost_power=%s)\n",
                lost ? "yes" : "no");
  return true;
}

bool Pcf8523Rtc::lostPower() {
  if (!available_) {
    return true;
  }
  return !gPcf8523.initialized() || gPcf8523.lostPower();
}

bool Pcf8523Rtc::readEpoch(uint32_t& epoch) {
  if (!available_ || lostPower()) {
    return false;
  }
  epoch = gPcf8523.now().unixtime();
  return true;
}

bool Pcf8523Rtc::writeEpoch(uint32_t epoch) {
  if (!available_) {
    return false;
  }
  gPcf8523.adjust(DateTime(epoch));
  gPcf8523.start();
  return true;
}
