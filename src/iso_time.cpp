#include "iso_time.h"

#include <stdio.h>

namespace questcam {
namespace {

constexpr uint32_t kSecondsPerDay = 86400U;
// 2020-01-01T00:00:00Z .. 2100-12-31T23:59:59Z.
constexpr uint32_t kMinEpoch = 1577836800U;
constexpr uint32_t kMaxEpoch = 4133980799U;
constexpr size_t kIsoLength = 20;

}  // namespace

int64_t daysFromCivil(int64_t year, unsigned month, unsigned day) {
  year -= month <= 2 ? 1 : 0;
  const int64_t era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(year - era * 400);
  const unsigned shifted = month > 2 ? month - 3 : month + 9;
  const unsigned doy = (153U * shifted + 2U) / 5U + day - 1U;
  const unsigned doe = yoe * 365U + yoe / 4U - yoe / 100U + doy;
  return era * 146097 + static_cast<int64_t>(doe) - 719468;
}

void civilFromDays(int64_t days, int64_t& year, unsigned& month, unsigned& day) {
  days += 719468;
  const int64_t era = (days >= 0 ? days : days - 146096) / 146097;
  const unsigned doe = static_cast<unsigned>(days - era * 146097);
  const unsigned yoe =
      (doe - doe / 1460U + doe / 36524U - doe / 146096U) / 365U;
  const int64_t y = static_cast<int64_t>(yoe) + era * 400;
  const unsigned doy = doe - (365U * yoe + yoe / 4U - yoe / 100U);
  const unsigned mp = (5U * doy + 2U) / 153U;
  day = doy - (153U * mp + 2U) / 5U + 1U;
  month = mp < 10U ? mp + 3U : mp - 9U;
  year = y + (month <= 2U ? 1 : 0);
}

bool isPlausibleEpoch(uint32_t epoch) {
  return epoch >= kMinEpoch && epoch <= kMaxEpoch;
}

bool civilFromEpoch(uint32_t epoch, CivilTime& out) {
  if (!isPlausibleEpoch(epoch)) {
    return false;
  }
  const int64_t days = static_cast<int64_t>(epoch / kSecondsPerDay);
  const uint32_t remainder = epoch % kSecondsPerDay;

  int64_t year = 0;
  unsigned month = 0;
  unsigned day = 0;
  civilFromDays(days, year, month, day);

  out.year = static_cast<uint16_t>(year);
  out.month = static_cast<uint8_t>(month);
  out.day = static_cast<uint8_t>(day);
  out.hour = static_cast<uint8_t>(remainder / 3600U);
  out.minute = static_cast<uint8_t>((remainder % 3600U) / 60U);
  out.second = static_cast<uint8_t>(remainder % 60U);
  return true;
}

size_t formatIso8601(uint32_t epoch, char* buffer, size_t capacity) {
  if (buffer == nullptr || capacity <= kIsoLength) {
    return 0;
  }
  CivilTime time;
  if (!civilFromEpoch(epoch, time)) {
    return 0;
  }
  const int written =
      snprintf(buffer, capacity, "%04u-%02u-%02uT%02u:%02u:%02uZ", time.year,
               time.month, time.day, time.hour, time.minute, time.second);
  if (written < 0 || static_cast<size_t>(written) != kIsoLength) {
    return 0;
  }
  return kIsoLength;
}

bool civilFromEpochOffset(uint32_t epoch, int32_t offsetSeconds,
                          CivilTime& out) {
  if (!isPlausibleEpoch(epoch)) {
    return false;
  }
  const int64_t local = static_cast<int64_t>(epoch) + offsetSeconds;
  int64_t days = local / static_cast<int64_t>(kSecondsPerDay);
  int64_t remainder = local % static_cast<int64_t>(kSecondsPerDay);
  if (remainder < 0) {
    remainder += kSecondsPerDay;
    days -= 1;
  }

  int64_t year = 0;
  unsigned month = 0;
  unsigned day = 0;
  civilFromDays(days, year, month, day);

  out.year = static_cast<uint16_t>(year);
  out.month = static_cast<uint8_t>(month);
  out.day = static_cast<uint8_t>(day);
  out.hour = static_cast<uint8_t>(remainder / 3600);
  out.minute = static_cast<uint8_t>((remainder % 3600) / 60);
  out.second = static_cast<uint8_t>(remainder % 60);
  return true;
}

size_t formatUtcOffset(int32_t offsetSeconds, char* buffer, size_t capacity) {
  constexpr size_t kOffsetLength = 6;
  if (buffer == nullptr || capacity <= kOffsetLength) {
    return 0;
  }
  const char sign = offsetSeconds < 0 ? '-' : '+';
  const uint32_t magnitude = static_cast<uint32_t>(
      offsetSeconds < 0 ? -static_cast<int64_t>(offsetSeconds)
                        : static_cast<int64_t>(offsetSeconds));
  uint32_t minutes = magnitude / 60U;
  if (minutes > 99U * 60U + 59U) {
    minutes = 99U * 60U + 59U;
  }
  const int written = snprintf(buffer, capacity, "%c%02u:%02u", sign,
                               static_cast<unsigned>(minutes / 60U),
                               static_cast<unsigned>(minutes % 60U));
  if (written < 0 || static_cast<size_t>(written) != kOffsetLength) {
    return 0;
  }
  return kOffsetLength;
}

size_t formatIso8601Local(uint32_t epoch, int32_t offsetSeconds, char* buffer,
                          size_t capacity) {
  if (buffer == nullptr || capacity <= kIsoLocalLength) {
    return 0;
  }
  CivilTime time;
  if (!civilFromEpochOffset(epoch, offsetSeconds, time)) {
    return 0;
  }
  char offset[8];
  if (formatUtcOffset(offsetSeconds, offset, sizeof(offset)) == 0) {
    return 0;
  }
  const int written =
      snprintf(buffer, capacity, "%04u-%02u-%02uT%02u:%02u:%02u%s", time.year,
               time.month, time.day, time.hour, time.minute, time.second,
               offset);
  if (written < 0 || static_cast<size_t>(written) != kIsoLocalLength) {
    return 0;
  }
  return kIsoLocalLength;
}

}  // namespace questcam
