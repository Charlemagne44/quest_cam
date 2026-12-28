#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <stddef.h>
#include <stdint.h>

#include "rtc_source.h"
#include "tz_local.h"

// Wall clock for quest rotation and capture timestamps.
//
// Four sources, in order of trust: NTP (Wi-Fi), the browser (POST /api/time),
// an external PCF8523 RTC (0x68), and the virtual date persisted in NVS (with
// ESP32 internal-RTC continuity across deep sleep). Until a real clock arrives
// the clock is date-only and reports itself as `virtual`.
//
// At boot the clock is restored immediately from the RTC/deep-sleep/NVS so the
// quest can render without the radio. BootTimeSyncPolicy (time_sync_policy.h)
// then runs a bounded NTP sync whenever a saved network connects and replaces
// that restored time: the RTC is the offline cache, not the authority when
// Wi-Fi is reachable.
//
// The epoch is always UTC (in memory, in NVS, and in the RTC). A POSIX TZ rule,
// also in NVS, turns it into local time: year()/month()/day() are the *local*
// calendar date, so the quest day rolls over at local midnight, and nowIso()
// carries the local UTC offset. The default zone is UTC until the browser or
// `TZ` sets one.

enum class TimeSource : uint8_t {
  Virtual = 0,
  Ntp = 1,
  Browser = 2,
  Rtc = 3,
};

class QuestClock {
 public:
  // Loads time from external RTC (if present and valid), else ESP32 internal
  // RTC on deep-sleep wake, else persisted NVS epoch/date, else 2026-01-01.
  bool begin(RtcSource* rtc = nullptr, bool deepSleepWake = false);

  // Syncs the current wall clock to the ESP32 internal RTC and NVS right before
  // entering deep sleep so time does not rewind on the next wake.
  void prepareForSleep();

  bool hasRtc() const { return rtc_ != nullptr && rtc_->available(); }

  // Returns false (and leaves the clock untouched) for an invalid date.
  bool setDate(uint16_t year, uint8_t month, uint8_t day);

  // Sets the wall clock. Rejects implausible epochs and large backwards jumps.
  bool setEpoch(uint32_t epoch, TimeSource source);

  // Advances one calendar day and persists it.
  bool advanceDay();

  // Returns true when the calendar date changed.
  bool tick();

  uint16_t year() const { return year_; }
  uint8_t month() const { return month_; }
  uint8_t day() const { return day_; }
  uint16_t dayOfYear() const;

  bool hasRealTime() const { return hasEpoch_; }
  uint32_t nowEpoch() const;
  TimeSource timeSource() const { return source_; }
  const char* timeSourceName() const;
  // True once NTP or browser time set the clock during this boot; a
  // deep-sleep wake counts as a fresh boot.
  bool syncedThisBoot() const { return syncedThisBoot_; }
  // True when the current epoch came from a network source (NTP/browser).
  bool hasNetworkTime() const {
    return source_ == TimeSource::Ntp || source_ == TimeSource::Browser;
  }

  // Local time with offset, "YYYY-MM-DDTHH:MM:SS-05:00", else
  // "<date>T00:00:00<offset>". Needs at least kIsoLocalLength + 1 bytes.
  size_t nowIso(char* buffer, size_t capacity) const;

  // POSIX TZ rule in effect, e.g. "EST5EDT,M3.2.0,M11.1.0" (default "UTC0").
  const char* timeZone() const { return tz_; }

  // Validates, applies, and persists a rule, then recomputes the local date.
  // Returns false (and changes nothing) for an invalid rule. Callers refresh
  // the quest afterwards because the local date may have changed.
  bool setTimeZone(const char* tz);

  // Seconds east of UTC right now.
  int32_t utcOffsetSeconds() const;

 private:
  void persist();
  void applyEpochToDate();
  void writeRtc(uint32_t epoch);

  RtcSource* rtc_ = nullptr;
  Preferences prefs_;
  bool prefsReady_ = false;
  char tz_[questcam::kTimeZoneMax + 1] = "UTC0";

  uint16_t year_ = 2026;
  uint8_t month_ = 1;
  uint8_t day_ = 1;

  bool hasEpoch_ = false;
  bool syncedThisBoot_ = false;
  uint32_t epoch_ = 0;
  uint32_t epochSetMs_ = 0;
  TimeSource source_ = TimeSource::Virtual;

  uint32_t lastAdvanceMs_ = 0;
};
