#include "clock.h"

#include <stdio.h>
#include <sys/time.h>
#include <time.h>

#include "gregorian.h"
#include "iso_time.h"

namespace {

constexpr const char* kNamespace = "qc_cal";
constexpr uint32_t kDayMs = 24UL * 60UL * 60UL * 1000UL;
constexpr uint16_t kDefaultYear = 2026;
constexpr uint8_t kDefaultMonth = 1;
constexpr uint8_t kDefaultDay = 1;

void syncSystemClock(uint32_t epoch) {
  struct timeval tv;
  tv.tv_sec = static_cast<time_t>(epoch);
  tv.tv_usec = 0;
  settimeofday(&tv, nullptr);
}

// Local civil time for a UTC epoch under the currently applied zone.
bool localCivil(uint32_t epoch, questcam::CivilTime& out) {
  return questcam::civilFromEpochOffset(
      epoch, questcam::localOffsetSeconds(epoch), out);
}

// UTC epoch of 00:00 local time on a calendar date. Two passes because the
// offset can differ between UTC midnight and local midnight (daylight saving).
bool localMidnightEpoch(uint16_t year, uint8_t month, uint8_t day,
                        uint32_t& out) {
  const int64_t guess = questcam::daysFromCivil(year, month, day) * 86400LL;
  if (guess <= 0 || guess > 0xFFFFFFFFLL) {
    return false;
  }
  int64_t epoch =
      guess - questcam::localOffsetSeconds(static_cast<uint32_t>(guess));
  if (epoch <= 0 || epoch > 0xFFFFFFFFLL) {
    return false;
  }
  epoch = guess - questcam::localOffsetSeconds(static_cast<uint32_t>(epoch));
  if (epoch <= 0 || epoch > 0xFFFFFFFFLL ||
      !questcam::isPlausibleEpoch(static_cast<uint32_t>(epoch))) {
    return false;
  }
  out = static_cast<uint32_t>(epoch);
  return true;
}

TimeSource sourceFromCode(uint8_t code) {
  switch (code) {
    case 1:
      return TimeSource::Ntp;
    case 2:
      return TimeSource::Browser;
    case 3:
      return TimeSource::Rtc;
    default:
      return TimeSource::Virtual;
  }
}

}  // namespace

bool QuestClock::begin(RtcSource* rtc, bool deepSleepWake) {
  rtc_ = rtc;
  syncedThisBoot_ = false;
  prefsReady_ = prefs_.begin(kNamespace, false);

  // The zone must be applied before the epoch is turned into a local date.
  const String savedZone = prefsReady_
                               ? prefs_.getString("tz", questcam::kDefaultTimeZone)
                               : String(questcam::kDefaultTimeZone);
  if (questcam::applyTimeZone(savedZone.c_str())) {
    snprintf(tz_, sizeof(tz_), "%s", savedZone.c_str());
  } else {
    Serial.printf("QuestClock: ignoring invalid saved zone '%s'\n",
                  savedZone.c_str());
    questcam::applyTimeZone(questcam::kDefaultTimeZone);
    snprintf(tz_, sizeof(tz_), "%s", questcam::kDefaultTimeZone);
  }

  const uint32_t storedEpoch = prefsReady_ ? prefs_.getUInt("epoch", 0) : 0;
  const TimeSource storedSource =
      prefsReady_ ? sourceFromCode(prefs_.getUChar("esrc", 0))
                  : TimeSource::Virtual;

  // 1. Prefer an external RTC when attached and holding valid time.
  bool restored = false;
  if (rtc_ != nullptr && rtc_->available() && !rtc_->lostPower()) {
    uint32_t rtcEpoch = 0;
    if (rtc_->readEpoch(rtcEpoch) && questcam::isPlausibleEpoch(rtcEpoch)) {
      epoch_ = rtcEpoch;
      epochSetMs_ = millis();
      hasEpoch_ = true;
      source_ = TimeSource::Rtc;
      syncSystemClock(epoch_);
      applyEpochToDate();
      persist();
      restored = true;
      Serial.printf("QuestClock: restored %04u-%02u-%02u from external RTC\n",
                    year_, month_, day_);
    }
  }

  // 2. Across deep sleep without an external RTC, ESP32's internal RTC keeps
  // ticking across sleep cycles and avoids rewinding to the last NVS write.
  if (!restored && deepSleepWake) {
    const time_t sysNow = time(nullptr);
    if (sysNow > 0 && sysNow <= 0xFFFFFFFFLL) {
      const uint32_t sysEpoch = static_cast<uint32_t>(sysNow);
      if (questcam::isPlausibleEpoch(sysEpoch) && sysEpoch >= storedEpoch) {
        epoch_ = sysEpoch;
        epochSetMs_ = millis();
        hasEpoch_ = true;
        source_ = storedEpoch != 0 ? storedSource : TimeSource::Virtual;
        applyEpochToDate();
        persist();
        restored = true;
        Serial.printf("QuestClock: restored %04u-%02u-%02u from internal RTC (%s)\n",
                      year_, month_, day_, timeSourceName());
      }
    }
  }

  // 3. Fall back to NVS epoch or virtual date.
  if (!restored) {
    if (!prefsReady_) {
      Serial.println(F("QuestClock: NVS unavailable — date resets each boot"));
      lastAdvanceMs_ = millis();
      return true;
    }

    if (storedEpoch != 0 && questcam::isPlausibleEpoch(storedEpoch)) {
      epoch_ = storedEpoch;
      epochSetMs_ = millis();
      hasEpoch_ = true;
      source_ = storedSource;
      syncSystemClock(epoch_);
      applyEpochToDate();
      Serial.printf("QuestClock: restored %04u-%02u-%02u from NVS (%s)\n",
                    year_, month_, day_, timeSourceName());
    } else {
      const bool hasDate = prefs_.getBool("dset", false);
      const uint16_t storedYear = prefs_.getUShort("year", kDefaultYear);
      const uint8_t storedMonth = prefs_.getUChar("month", kDefaultMonth);
      const uint8_t storedDay = prefs_.getUChar("day", kDefaultDay);

      if (hasDate &&
          questcam::isValidDate(storedYear, storedMonth, storedDay)) {
        year_ = storedYear;
        month_ = storedMonth;
        day_ = storedDay;
        Serial.printf("QuestClock: restored %04u-%02u-%02u (virtual)\n", year_,
                      month_, day_);
      } else {
        year_ = kDefaultYear;
        month_ = kDefaultMonth;
        day_ = kDefaultDay;
        persist();
        Serial.printf("QuestClock: initialized %04u-%02u-%02u (set with DATE)\n",
                      year_, month_, day_);
      }
    }
  }

  lastAdvanceMs_ = millis();
  return true;
}

void QuestClock::prepareForSleep() {
  if (!hasEpoch_) {
    return;
  }
  epoch_ = nowEpoch();
  epochSetMs_ = millis();
  syncSystemClock(epoch_);
  persist();
}

void QuestClock::writeRtc(uint32_t epoch) {
  if (rtc_ == nullptr || !rtc_->available()) {
    return;
  }
  if (!rtc_->writeEpoch(epoch)) {
    Serial.println(F("QuestClock: failed to update external RTC"));
  }
}

void QuestClock::applyEpochToDate() {
  questcam::CivilTime time;
  if (localCivil(nowEpoch(), time)) {
    year_ = time.year;
    month_ = time.month;
    day_ = time.day;
  }
}

bool QuestClock::setDate(uint16_t year, uint8_t month, uint8_t day) {
  if (!questcam::isValidDate(year, month, day)) {
    return false;
  }
  year_ = year;
  month_ = month;
  day_ = day;

  // A manual date is local midnight of that day, so captured_at stays
  // coherent. Dates outside the supported epoch range fall back to date-only
  // mode.
  uint32_t midnight = 0;
  if (localMidnightEpoch(year, month, day, midnight)) {
    epoch_ = midnight;
    epochSetMs_ = millis();
    hasEpoch_ = true;
    source_ = TimeSource::Virtual;
    syncedThisBoot_ = false;
    syncSystemClock(epoch_);
    writeRtc(epoch_);
  } else {
    hasEpoch_ = false;
    source_ = TimeSource::Virtual;
    syncedThisBoot_ = false;
  }

  persist();
  lastAdvanceMs_ = millis();
  return true;
}

bool QuestClock::setEpoch(uint32_t epoch, TimeSource source) {
  if (!questcam::isPlausibleEpoch(epoch)) {
    return false;
  }
  const bool authoritative =
      source == TimeSource::Ntp || source == TimeSource::Browser;
  // Allow the first authoritative NTP/browser update after boot/wake (or any
  // update replacing virtual/RTC time) to correct oscillator drift even if the
  // clock ran fast across deep sleep.
  const bool allowBackwardsCorrection =
      authoritative &&
      (!syncedThisBoot_ || source_ == TimeSource::Virtual ||
       source_ == TimeSource::Rtc);
  if (hasEpoch_ && !allowBackwardsCorrection && epoch + 5U < nowEpoch()) {
    Serial.println(F("QuestClock: refusing a backwards time jump"));
    return false;
  }
  epoch_ = epoch;
  epochSetMs_ = millis();
  hasEpoch_ = true;
  source_ = source;
  if (authoritative) {
    syncedThisBoot_ = true;
  }
  syncSystemClock(epoch_);
  writeRtc(epoch_);
  applyEpochToDate();
  persist();
  lastAdvanceMs_ = millis();
  Serial.printf("QuestClock: set %04u-%02u-%02u (%s)\n", year_, month_, day_,
                timeSourceName());
  return true;
}

bool QuestClock::advanceDay() {
  if (hasEpoch_) {
    epoch_ = nowEpoch() + 86400U;
    epochSetMs_ = millis();
    syncSystemClock(epoch_);
    writeRtc(epoch_);
    applyEpochToDate();
    persist();
    lastAdvanceMs_ = millis();
    return true;
  }

  uint16_t nextYear = year_;
  uint8_t nextMonth = month_;
  uint8_t nextDay = day_;
  questcam::nextCalendarDay(nextYear, nextMonth, nextDay);
  if (nextYear == year_ && nextMonth == month_ && nextDay == day_) {
    return false;
  }
  year_ = nextYear;
  month_ = nextMonth;
  day_ = nextDay;
  persist();
  lastAdvanceMs_ = millis();
  return true;
}

bool QuestClock::tick() {
  if (hasEpoch_) {
    questcam::CivilTime time;
    if (!localCivil(nowEpoch(), time)) {
      return false;
    }
    if (time.year == year_ && time.month == month_ && time.day == day_) {
      return false;
    }
    year_ = time.year;
    month_ = time.month;
    day_ = time.day;
    persist();
    lastAdvanceMs_ = millis();
    return true;
  }

  if (millis() - lastAdvanceMs_ < kDayMs) {
    return false;
  }
  return advanceDay();
}

uint16_t QuestClock::dayOfYear() const {
  return questcam::computeDayOfYear(year_, month_, day_);
}

uint32_t QuestClock::nowEpoch() const {
  if (hasEpoch_) {
    return epoch_ + (millis() - epochSetMs_) / 1000U;
  }
  const int64_t days = questcam::daysFromCivil(year_, month_, day_);
  if (days <= 0) {
    return 0;
  }
  return static_cast<uint32_t>(days) * 86400U;
}

const char* QuestClock::timeSourceName() const {
  switch (source_) {
    case TimeSource::Ntp:
      return "ntp";
    case TimeSource::Browser:
      return "browser";
    case TimeSource::Rtc:
      return "rtc";
    default:
      return "virtual";
  }
}

size_t QuestClock::nowIso(char* buffer, size_t capacity) const {
  if (buffer == nullptr || capacity == 0) {
    return 0;
  }
  const int32_t offset = utcOffsetSeconds();
  if (hasEpoch_) {
    return questcam::formatIso8601Local(nowEpoch(), offset, buffer, capacity);
  }
  char offsetText[8];
  if (questcam::formatUtcOffset(offset, offsetText, sizeof(offsetText)) == 0) {
    return 0;
  }
  const int written = snprintf(buffer, capacity, "%04u-%02u-%02uT00:00:00%s",
                               year_, month_, day_, offsetText);
  if (written < 0 || static_cast<size_t>(written) >= capacity) {
    return 0;
  }
  return static_cast<size_t>(written);
}

int32_t QuestClock::utcOffsetSeconds() const {
  return questcam::localOffsetSeconds(nowEpoch());
}

bool QuestClock::setTimeZone(const char* tz) {
  if (!questcam::applyTimeZone(tz)) {
    return false;
  }
  snprintf(tz_, sizeof(tz_), "%s", tz);
  if (hasEpoch_) {
    applyEpochToDate();
  }
  if (prefsReady_) {
    prefs_.putString("tz", tz_);
  }
  persist();
  lastAdvanceMs_ = millis();
  Serial.printf("QuestClock: zone %s -> local date %04u-%02u-%02u\n", tz_,
                year_, month_, day_);
  return true;
}

void QuestClock::persist() {
  if (!prefsReady_) {
    return;
  }
  prefs_.putUShort("year", year_);
  prefs_.putUChar("month", month_);
  prefs_.putUChar("day", day_);
  prefs_.putBool("dset", true);
  if (hasEpoch_) {
    prefs_.putUInt("epoch", epoch_);
    prefs_.putUChar("esrc", static_cast<uint8_t>(source_));
  }
}
