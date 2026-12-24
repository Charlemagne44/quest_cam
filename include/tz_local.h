#pragma once

#include <stddef.h>
#include <stdint.h>

// Local time zone support. The camera stores a POSIX TZ rule such as
// "EST5EDT,M3.2.0,M11.1.0" so daylight saving needs no manual update. The
// clock itself stays UTC; this only answers "what is the offset right now".
//
// Kept out of iso_time.cpp on purpose: that file is pure arithmetic with no
// libc time dependency. This one needs setenv/tzset/localtime_r, which exist on
// the ESP32 (newlib) and on the host test toolchain.

namespace questcam {

constexpr size_t kTimeZoneMax = 47;
constexpr const char* kDefaultTimeZone = "UTC0";

// Structural check of a POSIX TZ string: std name, offset, and, when a DST
// name is present, both transition rules. Rejects anything that is not a
// plausible rule so a typo cannot silently become UTC.
bool isValidPosixTz(const char* tz);

// Validates, then applies the rule (setenv("TZ") + tzset). Returns false and
// changes nothing when the rule is invalid.
bool applyTimeZone(const char* tz);

// Seconds east of UTC at `epoch` under the currently applied rule. Computed
// from localtime_r fields, so it does not depend on tm_gmtoff being present.
int32_t localOffsetSeconds(uint32_t epoch);

}  // namespace questcam
