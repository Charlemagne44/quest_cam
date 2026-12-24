#pragma once

#include <stddef.h>
#include <stdint.h>

// Pure UTC time helpers. No Arduino or libc time dependency, so the native
// test env can compile them directly (Linux CI has no strlcpy, etc.).

namespace questcam {

struct CivilTime {
  uint16_t year;
  uint8_t month;
  uint8_t day;
  uint8_t hour;
  uint8_t minute;
  uint8_t second;
};

// Days since 1970-01-01 for a proleptic Gregorian date. Negative before 1970.
int64_t daysFromCivil(int64_t year, unsigned month, unsigned day);

// Inverse of daysFromCivil.
void civilFromDays(int64_t days, int64_t& year, unsigned& month, unsigned& day);

// Converts epoch seconds to UTC civil time. Rejects dates outside 2020..2100.
bool civilFromEpoch(uint32_t epoch, CivilTime& out);

// Formats "YYYY-MM-DDTHH:MM:SSZ". Returns 20 on success, 0 on failure.
size_t formatIso8601(uint32_t epoch, char* buffer, size_t capacity);

// Length of "YYYY-MM-DDTHH:MM:SS+HH:MM", the local-time stamp form.
constexpr size_t kIsoLocalLength = 25;

// Converts a UTC epoch to civil time shifted by `offsetSeconds` (seconds east
// of UTC). The epoch itself must be plausible; the shifted date may land just
// outside 2020..2100.
bool civilFromEpochOffset(uint32_t epoch, int32_t offsetSeconds,
                          CivilTime& out);

// Formats "+HH:MM" / "-HH:MM" (whole minutes, truncated toward zero). Returns
// 6 on success, 0 when the buffer is too small.
size_t formatUtcOffset(int32_t offsetSeconds, char* buffer, size_t capacity);

// Formats "YYYY-MM-DDTHH:MM:SS+HH:MM" in local time. Returns kIsoLocalLength
// on success, 0 on failure. `capacity` must be at least kIsoLocalLength + 1.
size_t formatIso8601Local(uint32_t epoch, int32_t offsetSeconds, char* buffer,
                          size_t capacity);

// True for 2020-01-01T00:00:00Z .. 2100-12-31T23:59:59Z inclusive.
bool isPlausibleEpoch(uint32_t epoch);

}  // namespace questcam
