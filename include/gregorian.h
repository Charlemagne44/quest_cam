#pragma once

#include <stdint.h>

// Pure calendar helpers. No Arduino dependencies, so the native test env can
// compile them directly.

namespace questcam {

bool isLeapYear(uint16_t year);
uint8_t daysInMonth(uint16_t year, uint8_t month);
bool isValidDate(uint16_t year, uint8_t month, uint8_t day);

// Day-of-year in 1..366, or 0 when the date is invalid.
uint16_t computeDayOfYear(uint16_t year, uint8_t month, uint8_t day);

// Length of the season-year that begins on March 1 of `seasonYear`. The
// season-year ends on the last day of February in `seasonYear + 1`, so the
// leap day is determined by that February, not by `seasonYear` itself.
uint16_t daysInSeasonYear(uint16_t seasonYear);

// Day index 0..365 inside the season-year that begins March 1. Winter starts
// at 275 and runs through the end of February. Returns 0 for an invalid date.
uint16_t seasonDayIndex(uint16_t year, uint8_t month, uint8_t day);

// Advances a valid date by one calendar day. Leaves invalid dates untouched.
void nextCalendarDay(uint16_t& year, uint8_t& month, uint8_t& day);

}  // namespace questcam
