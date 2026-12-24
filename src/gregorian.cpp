#include "gregorian.h"

namespace questcam {
namespace {

const uint16_t kCumulativeDays[] = {0,   31,  59,  90,  120, 151,
                                    181, 212, 243, 273, 304, 334};

const uint8_t kMonthLengths[] = {31, 28, 31, 30, 31, 30,
                                 31, 31, 30, 31, 30, 31};

}  // namespace

bool isLeapYear(uint16_t year) {
  return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

uint8_t daysInMonth(uint16_t year, uint8_t month) {
  if (month < 1 || month > 12) {
    return 0;
  }
  if (month == 2 && isLeapYear(year)) {
    return 29;
  }
  return kMonthLengths[month - 1];
}

bool isValidDate(uint16_t year, uint8_t month, uint8_t day) {
  if (year == 0 || month < 1 || month > 12 || day < 1) {
    return false;
  }
  return day <= daysInMonth(year, month);
}

uint16_t computeDayOfYear(uint16_t year, uint8_t month, uint8_t day) {
  if (!isValidDate(year, month, day)) {
    return 0;
  }
  uint16_t dayOfYear = kCumulativeDays[month - 1] + day;
  if (isLeapYear(year) && month > 2) {
    ++dayOfYear;
  }
  return dayOfYear;
}

uint16_t daysInSeasonYear(uint16_t seasonYear) {
  if (seasonYear == 0xFFFFu) {
    return 365;
  }
  return static_cast<uint16_t>(
      365 + (isLeapYear(static_cast<uint16_t>(seasonYear + 1)) ? 1 : 0));
}

uint16_t seasonDayIndex(uint16_t year, uint8_t month, uint8_t day) {
  if (!isValidDate(year, month, day)) {
    return 0;
  }
  const uint16_t dayOfYear = computeDayOfYear(year, month, day);
  if (month >= 3) {
    const uint16_t beforeMarch = isLeapYear(year) ? 60 : 59;
    return static_cast<uint16_t>(dayOfYear - beforeMarch - 1);
  }
  // March 1 through December 31 is always 306 days, leap year or not.
  return static_cast<uint16_t>(306 + dayOfYear - 1);
}

void nextCalendarDay(uint16_t& year, uint8_t& month, uint8_t& day) {
  if (!isValidDate(year, month, day)) {
    return;
  }
  if (day < daysInMonth(year, month)) {
    ++day;
    return;
  }
  day = 1;
  if (month < 12) {
    ++month;
    return;
  }
  month = 1;
  if (year < 65535) {
    ++year;
  }
}

}  // namespace questcam
