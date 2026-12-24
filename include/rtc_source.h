#pragma once

#include <stdint.h>

// Minimal hardware abstraction for an external real-time clock storing UTC
// epochs. Keeps QuestClock decoupled from Wire / RTClib so host tests stay
// portable.

class RtcSource {
 public:
  virtual ~RtcSource() = default;
  virtual bool begin() = 0;
  virtual bool available() const = 0;
  virtual bool lostPower() = 0;
  virtual bool readEpoch(uint32_t& epoch) = 0;
  virtual bool writeEpoch(uint32_t epoch) = 0;
};

// PCF8523 I2C RTC breakout on the shared Wire bus (0x68). Call begin() after
// Wire.begin(). Safe when no RTC is attached: begin() returns false and
// QuestClock falls back to the ESP32 internal RTC / NVS.
class Pcf8523Rtc : public RtcSource {
 public:
  bool begin() override;
  bool available() const override { return available_; }
  bool lostPower() override;
  bool readEpoch(uint32_t& epoch) override;
  bool writeEpoch(uint32_t epoch) override;

 private:
  bool available_ = false;
};
