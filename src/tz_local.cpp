#include "tz_local.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "iso_time.h"

namespace questcam {
namespace {

bool isAlpha(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
bool isDigit(char c) { return c >= '0' && c <= '9'; }

class Cursor {
 public:
  explicit Cursor(const char* text) : p_(text) {}

  char peek() const { return *p_; }
  bool done() const { return *p_ == '\0'; }
  void advance() { ++p_; }

  bool eat(char c) {
    if (*p_ == c) {
      ++p_;
      return true;
    }
    return false;
  }

  // Unsigned decimal; false when there are no digits or it overflows `max`.
  bool number(unsigned maxValue, unsigned& out) {
    if (!isDigit(*p_)) {
      return false;
    }
    unsigned value = 0;
    while (isDigit(*p_)) {
      value = value * 10U + static_cast<unsigned>(*p_ - '0');
      if (value > maxValue) {
        return false;
      }
      ++p_;
    }
    out = value;
    return true;
  }

 private:
  const char* p_;
};

// std/dst name: three or more letters, or <...> with alphanumerics, '+', '-'.
bool parseName(Cursor& c) {
  if (c.eat('<')) {
    size_t length = 0;
    while (!c.done() && c.peek() != '>') {
      const char ch = c.peek();
      if (!isAlpha(ch) && !isDigit(ch) && ch != '+' && ch != '-') {
        return false;
      }
      c.advance();
      ++length;
    }
    return length >= 1 && c.eat('>');
  }
  size_t length = 0;
  while (isAlpha(c.peek())) {
    c.advance();
    ++length;
  }
  return length >= 3;
}

// [+-]hh[:mm[:ss]]
bool parseHms(Cursor& c, unsigned maxHours) {
  if (!c.eat('+')) {
    c.eat('-');
  }
  unsigned value = 0;
  if (!c.number(maxHours, value)) {
    return false;
  }
  if (c.eat(':')) {
    if (!c.number(59, value)) {
      return false;
    }
    if (c.eat(':') && !c.number(59, value)) {
      return false;
    }
  }
  return true;
}

// Mm.w.d | Jn | n, each with an optional /time.
bool parseRule(Cursor& c) {
  unsigned value = 0;
  if (c.eat('M')) {
    if (!c.number(12, value) || value < 1 || !c.eat('.')) {
      return false;
    }
    if (!c.number(5, value) || value < 1 || !c.eat('.')) {
      return false;
    }
    if (!c.number(6, value)) {
      return false;
    }
  } else if (c.eat('J')) {
    if (!c.number(365, value) || value < 1) {
      return false;
    }
  } else if (!c.number(365, value)) {
    return false;
  }
  if (c.eat('/')) {
    return parseHms(c, 167);
  }
  return true;
}

}  // namespace

bool isValidPosixTz(const char* tz) {
  if (tz == nullptr) {
    return false;
  }
  const size_t length = strlen(tz);
  if (length == 0 || length > kTimeZoneMax) {
    return false;
  }

  Cursor c(tz);
  if (!parseName(c) || !parseHms(c, 24)) {
    return false;
  }
  if (c.done()) {
    return true;  // fixed offset, no daylight saving
  }

  if (!parseName(c)) {
    return false;
  }
  if (!c.done() && c.peek() != ',') {
    if (!parseHms(c, 24)) {
      return false;
    }
  }
  // A DST name must come with explicit rules; the default rules differ
  // between libc implementations.
  if (!c.eat(',') || !parseRule(c) || !c.eat(',') || !parseRule(c)) {
    return false;
  }
  return c.done();
}

bool applyTimeZone(const char* tz) {
  if (!isValidPosixTz(tz)) {
    return false;
  }
  if (setenv("TZ", tz, 1) != 0) {
    return false;
  }
  tzset();
  return true;
}

int32_t localOffsetSeconds(uint32_t epoch) {
  const time_t instant = static_cast<time_t>(epoch);
  struct tm local;
  memset(&local, 0, sizeof(local));
  if (localtime_r(&instant, &local) == nullptr) {
    return 0;
  }
  const int64_t days = daysFromCivil(static_cast<int64_t>(local.tm_year) + 1900,
                                     static_cast<unsigned>(local.tm_mon + 1),
                                     static_cast<unsigned>(local.tm_mday));
  const int64_t localSeconds = days * 86400LL + local.tm_hour * 3600LL +
                               local.tm_min * 60LL + local.tm_sec;
  return static_cast<int32_t>(localSeconds - static_cast<int64_t>(epoch));
}

}  // namespace questcam
