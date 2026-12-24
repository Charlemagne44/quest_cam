#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <unity.h>

#include "button_gesture.h"
#include "capture_index.h"
#include "capture_naming.h"
#include "idle_timer.h"
#include "iso_time.h"
#include "tz_local.h"

// Local time zone, offset timestamps, and the shutter gesture. Suites are split
// from test_web_core.cpp so each file stays about one topic.

using namespace questcam;

namespace {

constexpr const char* kEastern = "EST5EDT,M3.2.0,M11.1.0";
constexpr const char* kSydney = "AEST-10AEDT,M10.1.0,M4.1.0/3";

uint32_t epochOf(int year, unsigned month, unsigned day, unsigned hour,
                 unsigned minute, unsigned second) {
  const int64_t days = daysFromCivil(year, month, day);
  return static_cast<uint32_t>(days * 86400LL + hour * 3600LL + minute * 60LL +
                               second);
}

}  // namespace

// ---------------------------------------------------------------- validation

static void test_tz_accepts_real_rules() {
  const char* good[] = {
      "UTC0",
      "HST10",
      "IST-5:30",
      "<-03>3",
      "<+03>-3",
      "NST3:30NDT,M3.2.0,M11.1.0",
      kEastern,
      kSydney,
      "CET-1CEST,M3.5.0,M10.5.0/3",
      "GMT0BST,M3.5.0/1,M10.5.0",
      "UTC-5:30",
  };
  for (const char* tz : good) {
    TEST_ASSERT_TRUE_MESSAGE(isValidPosixTz(tz), tz);
  }
}

static void test_tz_rejects_bad_rules() {
  const char* bad[] = {
      "",
      "EST",                      // no offset
      "5",                        // no name
      "ES5",                      // name too short
      "America/New_York",         // IANA name, not a POSIX rule
      "EST5EDT",                  // DST name without rules
      "EST5EDT,M13.1.0,M1.1.0",   // month 13
      "EST5EDT,M3.6.0,M11.1.0",   // week 6
      "EST5EDT,M3.2.7,M11.1.0",   // weekday 7
      "EST5EDT,M3.2.0",           // one rule only
      "EST25",                    // offset past 24 hours
      "EST5:60",                  // minutes out of range
      "<-03>",                    // quoted name, no offset
      "UTC0 extra",               // trailing junk
  };
  for (const char* tz : bad) {
    TEST_ASSERT_FALSE_MESSAGE(isValidPosixTz(tz), tz);
  }
  TEST_ASSERT_FALSE(isValidPosixTz(nullptr));

  char tooLong[kTimeZoneMax + 8];
  memset(tooLong, 'A', sizeof(tooLong) - 1);
  tooLong[sizeof(tooLong) - 1] = '\0';
  TEST_ASSERT_FALSE(isValidPosixTz(tooLong));
}

static void test_tz_apply_rejects_invalid_and_keeps_state() {
  TEST_ASSERT_TRUE(applyTimeZone(kEastern));
  const uint32_t winter = epochOf(2026, 1, 15, 12, 0, 0);
  TEST_ASSERT_EQUAL_INT32(-5 * 3600, localOffsetSeconds(winter));

  TEST_ASSERT_FALSE(applyTimeZone("nonsense"));
  TEST_ASSERT_EQUAL_INT32(-5 * 3600, localOffsetSeconds(winter));
  applyTimeZone(kDefaultTimeZone);
}

// ------------------------------------------------------------------- offsets

static void test_offset_utc_is_zero() {
  TEST_ASSERT_TRUE(applyTimeZone("UTC0"));
  TEST_ASSERT_EQUAL_INT32(0, localOffsetSeconds(epochOf(2026, 7, 1, 0, 0, 0)));
}

static void test_offset_eastern_follows_daylight_saving() {
  TEST_ASSERT_TRUE(applyTimeZone(kEastern));

  // 2026 spring forward: 02:00 EST on Mar 8 is 07:00Z.
  TEST_ASSERT_EQUAL_INT32(-5 * 3600,
                          localOffsetSeconds(epochOf(2026, 3, 8, 6, 59, 59)));
  TEST_ASSERT_EQUAL_INT32(-4 * 3600,
                          localOffsetSeconds(epochOf(2026, 3, 8, 7, 0, 0)));

  // Fall back: 02:00 EDT on Nov 1 is 06:00Z.
  TEST_ASSERT_EQUAL_INT32(-4 * 3600,
                          localOffsetSeconds(epochOf(2026, 11, 1, 5, 59, 59)));
  TEST_ASSERT_EQUAL_INT32(-5 * 3600,
                          localOffsetSeconds(epochOf(2026, 11, 1, 6, 0, 0)));

  // Today (2026-11-20) is standard time.
  TEST_ASSERT_EQUAL_INT32(-5 * 3600,
                          localOffsetSeconds(epochOf(2026, 11, 20, 15, 30, 0)));
  applyTimeZone(kDefaultTimeZone);
}

static void test_offset_southern_hemisphere() {
  TEST_ASSERT_TRUE(applyTimeZone(kSydney));
  // January is summer there: AEDT, +11.
  TEST_ASSERT_EQUAL_INT32(11 * 3600,
                          localOffsetSeconds(epochOf(2026, 1, 15, 0, 0, 0)));
  // July is AEST, +10.
  TEST_ASSERT_EQUAL_INT32(10 * 3600,
                          localOffsetSeconds(epochOf(2026, 7, 15, 0, 0, 0)));
  applyTimeZone(kDefaultTimeZone);
}

static void test_offset_half_hour_zones() {
  TEST_ASSERT_TRUE(applyTimeZone("IST-5:30"));
  TEST_ASSERT_EQUAL_INT32(19800,
                          localOffsetSeconds(epochOf(2026, 11, 20, 0, 0, 0)));
  TEST_ASSERT_TRUE(applyTimeZone("NST3:30NDT,M3.2.0,M11.1.0"));
  TEST_ASSERT_EQUAL_INT32(-12600,
                          localOffsetSeconds(epochOf(2026, 1, 15, 0, 0, 0)));
  TEST_ASSERT_EQUAL_INT32(-9000,
                          localOffsetSeconds(epochOf(2026, 7, 15, 0, 0, 0)));
  applyTimeZone(kDefaultTimeZone);
}

// ----------------------------------------------------------------- formatting

static void test_format_utc_offset() {
  char buffer[8];
  TEST_ASSERT_EQUAL_size_t(6, formatUtcOffset(0, buffer, sizeof(buffer)));
  TEST_ASSERT_EQUAL_STRING("+00:00", buffer);
  formatUtcOffset(-18000, buffer, sizeof(buffer));
  TEST_ASSERT_EQUAL_STRING("-05:00", buffer);
  formatUtcOffset(19800, buffer, sizeof(buffer));
  TEST_ASSERT_EQUAL_STRING("+05:30", buffer);
  formatUtcOffset(-12600, buffer, sizeof(buffer));
  TEST_ASSERT_EQUAL_STRING("-03:30", buffer);
  formatUtcOffset(45900, buffer, sizeof(buffer));
  TEST_ASSERT_EQUAL_STRING("+12:45", buffer);

  char tiny[6];
  TEST_ASSERT_EQUAL_size_t(0, formatUtcOffset(0, tiny, sizeof(tiny)));
  TEST_ASSERT_EQUAL_size_t(0, formatUtcOffset(0, nullptr, 8));
}

static void test_format_iso_local() {
  char buffer[32];
  const uint32_t epoch = epochOf(2026, 10, 12, 18, 24, 5);

  TEST_ASSERT_EQUAL_size_t(
      kIsoLocalLength, formatIso8601Local(epoch, -4 * 3600, buffer, sizeof(buffer)));
  TEST_ASSERT_EQUAL_STRING("2026-10-12T14:24:05-04:00", buffer);

  formatIso8601Local(epoch, 19800, buffer, sizeof(buffer));
  TEST_ASSERT_EQUAL_STRING("2026-10-12T23:54:05+05:30", buffer);

  formatIso8601Local(epoch, 0, buffer, sizeof(buffer));
  TEST_ASSERT_EQUAL_STRING("2026-10-12T18:24:05+00:00", buffer);
}

static void test_format_iso_local_crosses_midnight() {
  char buffer[32];
  // 03:00Z on the 21st is still the evening of the 20th in New York.
  formatIso8601Local(epochOf(2026, 11, 21, 3, 0, 0), -5 * 3600, buffer,
                     sizeof(buffer));
  TEST_ASSERT_EQUAL_STRING("2026-11-20T22:00:00-05:00", buffer);

  // And 23:30Z on the 20th is already the 21st in Sydney (+11 in summer).
  formatIso8601Local(epochOf(2026, 12, 20, 23, 30, 0), 11 * 3600, buffer,
                     sizeof(buffer));
  TEST_ASSERT_EQUAL_STRING("2026-12-21T10:30:00+11:00", buffer);
}

static void test_format_iso_local_rejects_bad_input() {
  char buffer[32];
  TEST_ASSERT_EQUAL_size_t(0, formatIso8601Local(0, 0, buffer, sizeof(buffer)));
  TEST_ASSERT_EQUAL_size_t(
      0, formatIso8601Local(epochOf(2026, 1, 1, 0, 0, 0), 0, nullptr, 32));
  // A 25-character stamp needs 26 bytes, not 25.
  char tight[kIsoLocalLength];
  TEST_ASSERT_EQUAL_size_t(
      0, formatIso8601Local(epochOf(2026, 1, 1, 0, 0, 0), 0, tight, sizeof(tight)));
}

// The quest day follows the local calendar, so the rollover is local midnight.
static void test_civil_from_epoch_offset_rolls_at_local_midnight() {
  CivilTime time;
  const int32_t eastern = -5 * 3600;

  TEST_ASSERT_TRUE(
      civilFromEpochOffset(epochOf(2026, 11, 21, 4, 59, 59), eastern, time));
  TEST_ASSERT_EQUAL_UINT8(20, time.day);
  TEST_ASSERT_EQUAL_UINT8(23, time.hour);
  TEST_ASSERT_EQUAL_UINT8(59, time.minute);

  TEST_ASSERT_TRUE(
      civilFromEpochOffset(epochOf(2026, 11, 21, 5, 0, 0), eastern, time));
  TEST_ASSERT_EQUAL_UINT8(21, time.day);
  TEST_ASSERT_EQUAL_UINT8(0, time.hour);
  TEST_ASSERT_EQUAL_UINT8(0, time.minute);

  // Year boundary: new year's day in Auckland while it is still the 31st in UTC.
  TEST_ASSERT_TRUE(civilFromEpochOffset(epochOf(2026, 12, 31, 12, 0, 0),
                                        13 * 3600, time));
  TEST_ASSERT_EQUAL_UINT16(2027, time.year);
  TEST_ASSERT_EQUAL_UINT8(1, time.month);
  TEST_ASSERT_EQUAL_UINT8(1, time.day);

  TEST_ASSERT_FALSE(civilFromEpochOffset(0, 0, time));
}

// --------------------------------------------------- naming and the index

static void test_capture_paths_use_the_local_date() {
  char jpg[64];
  char meta[64];
  // 10 pm on the 19th in New York: the file is dated the 19th, not the 20th.
  buildCapturePaths("2026-11-19T22:00:00-05:00", 9, jpg, sizeof(jpg), meta,
                    sizeof(meta));
  TEST_ASSERT_EQUAL_STRING("/captures/capture_20261119_000009.jpg", jpg);
  TEST_ASSERT_EQUAL_STRING("/captures/capture_20261119_000009.json", meta);
}

static void test_index_keeps_a_local_offset_timestamp() {
  CaptureIndexEntry entry;
  memset(&entry, 0, sizeof(entry));
  snprintf(entry.id, sizeof(entry.id), "capture_20261119_000009");
  snprintf(entry.questId, sizeof(entry.questId), "q327");
  snprintf(entry.prompt, sizeof(entry.prompt), "Something that has aged well");
  snprintf(entry.capturedAt, sizeof(entry.capturedAt),
           "2026-11-19T22:00:00-05:00");
  snprintf(entry.timeSource, sizeof(entry.timeSource), "ntp");
  entry.bytes = 1234;

  char line[kIndexLineMax];
  const size_t length = formatIndexLine(entry, line, sizeof(line));
  TEST_ASSERT_GREATER_THAN_size_t(0, length);

  CaptureIndexEntry parsed;
  TEST_ASSERT_TRUE(parseIndexLine(line, length, parsed));
  // The parser drops a field that does not fit, so this guards the buffer.
  TEST_ASSERT_EQUAL_STRING("2026-11-19T22:00:00-05:00", parsed.capturedAt);
}

static void test_index_roundtrips_a_free_shot() {
  CaptureIndexEntry entry;
  memset(&entry, 0, sizeof(entry));
  snprintf(entry.id, sizeof(entry.id), "capture_20261120_000010");
  snprintf(entry.capturedAt, sizeof(entry.capturedAt),
           "2026-11-20T10:30:05-05:00");
  snprintf(entry.timeSource, sizeof(entry.timeSource), "ntp");
  entry.bytes = 4321;

  char line[kIndexLineMax];
  const size_t length = formatIndexLine(entry, line, sizeof(line));
  TEST_ASSERT_GREATER_THAN_size_t(0, length);

  CaptureIndexEntry parsed;
  TEST_ASSERT_TRUE(parseIndexLine(line, length, parsed));
  TEST_ASSERT_EQUAL_STRING("", parsed.questId);
  TEST_ASSERT_EQUAL_STRING("", parsed.prompt);
  TEST_ASSERT_EQUAL_STRING("2026-11-20T10:30:05-05:00", parsed.capturedAt);
}

static void test_index_still_parses_legacy_utc_timestamps() {
  const char* line =
      "{\"id\":\"capture_20261012_000042\",\"quest_id\":\"q01\","
      "\"prompt\":\"Find a strong shadow\","
      "\"captured_at\":\"2026-10-12T18:24:05Z\",\"time_source\":\"ntp\","
      "\"bytes\":48213}";
  CaptureIndexEntry parsed;
  TEST_ASSERT_TRUE(parseIndexLine(line, strlen(line), parsed));
  TEST_ASSERT_EQUAL_STRING("2026-10-12T18:24:05Z", parsed.capturedAt);
}

// ------------------------------------------------------------ shutter gesture

namespace {

// Drives a ButtonGesture from a list of (time, pressed) samples and returns the
// events in order, ignoring None.
struct Sample {
  uint32_t atMs;
  bool pressed;
};

size_t run(ButtonGesture& gesture, const Sample* samples, size_t count,
           ButtonEvent* events, size_t eventCapacity) {
  size_t found = 0;
  for (size_t i = 0; i < count; ++i) {
    const ButtonEvent event = gesture.update(samples[i].pressed, samples[i].atMs);
    if (event != ButtonEvent::None && found < eventCapacity) {
      events[found++] = event;
    }
  }
  return found;
}

}  // namespace

static void test_gesture_short_press_fires_on_release() {
  ButtonGesture gesture(25, 2000);
  gesture.begin(false, 0);
  const Sample samples[] = {
      {100, true}, {130, true}, {200, true},  // pressed and debounced
      {300, false}, {340, false},             // released and debounced
  };
  ButtonEvent events[4];
  const size_t found = run(gesture, samples, 5, events, 4);
  TEST_ASSERT_EQUAL_size_t(1, found);
  TEST_ASSERT_TRUE(events[0] == ButtonEvent::Short);
}

static void test_gesture_short_press_waits_for_release() {
  ButtonGesture gesture(25, 2000);
  gesture.begin(false, 0);
  TEST_ASSERT_TRUE(gesture.update(true, 100) == ButtonEvent::None);
  TEST_ASSERT_TRUE(gesture.update(true, 130) == ButtonEvent::None);
  TEST_ASSERT_TRUE(gesture.held());
  TEST_ASSERT_TRUE(gesture.update(true, 900) == ButtonEvent::None);
}

static void test_gesture_long_press_fires_once_and_swallows_release() {
  ButtonGesture gesture(25, 2000);
  gesture.begin(false, 0);
  const Sample samples[] = {
      {100, true},  {130, true},   // down
      {1000, true}, {2100, true},  // not yet 2 s since the debounced press
      {2140, true},                // long fires here
      {3000, true},                // still held: no repeat
      {3100, false}, {3140, false} // release is swallowed
  };
  ButtonEvent events[4];
  const size_t found = run(gesture, samples, 8, events, 4);
  TEST_ASSERT_EQUAL_size_t(1, found);
  TEST_ASSERT_TRUE(events[0] == ButtonEvent::Long);
}

static void test_gesture_ignores_contact_bounce() {
  ButtonGesture gesture(25, 2000);
  gesture.begin(false, 0);
  const Sample samples[] = {
      {100, true}, {105, false}, {110, true}, {115, false},  // chatter
      {200, false},
  };
  ButtonEvent events[4];
  TEST_ASSERT_EQUAL_size_t(0, run(gesture, samples, 5, events, 4));
  TEST_ASSERT_FALSE(gesture.held());
}

static void test_gesture_two_taps_are_two_shorts() {
  ButtonGesture gesture(25, 2000);
  gesture.begin(false, 0);
  const Sample samples[] = {
      {100, true}, {130, true}, {200, false}, {230, false},
      {500, true}, {530, true}, {600, false}, {630, false},
  };
  ButtonEvent events[4];
  const size_t found = run(gesture, samples, 8, events, 4);
  TEST_ASSERT_EQUAL_size_t(2, found);
  TEST_ASSERT_TRUE(events[0] == ButtonEvent::Short);
  TEST_ASSERT_TRUE(events[1] == ButtonEvent::Short);
}

static void test_gesture_held_at_boot_is_consumed() {
  ButtonGesture gesture(25, 2000);
  gesture.begin(true, 0);  // button already down when the camera starts
  const Sample samples[] = {
      {1000, true}, {5000, true},  // no Long: the hold began before boot
      {5100, false}, {5140, false},
  };
  ButtonEvent events[4];
  TEST_ASSERT_EQUAL_size_t(0, run(gesture, samples, 4, events, 4));

  // A fresh press afterwards behaves normally.
  TEST_ASSERT_TRUE(gesture.update(true, 6000) == ButtonEvent::None);
  TEST_ASSERT_TRUE(gesture.update(true, 6030) == ButtonEvent::None);
  TEST_ASSERT_TRUE(gesture.update(false, 6100) == ButtonEvent::None);
  TEST_ASSERT_TRUE(gesture.update(false, 6130) == ButtonEvent::Short);
}

static void test_gesture_survives_millis_wraparound() {
  ButtonGesture gesture(25, 2000);
  const uint32_t start = 0xFFFFFF00u;  // 256 ms before the counter wraps
  gesture.begin(false, start);
  TEST_ASSERT_TRUE(gesture.update(true, start + 10) == ButtonEvent::None);
  TEST_ASSERT_TRUE(gesture.update(true, start + 40) == ButtonEvent::None);
  // 2.1 s later, well past the wrap.
  TEST_ASSERT_TRUE(gesture.update(true, start + 2140) == ButtonEvent::Long);
  // 5.1 s later, fires VeryLong once.
  TEST_ASSERT_TRUE(gesture.update(true, start + 5140) == ButtonEvent::VeryLong);
}

static void test_gesture_very_long_press_fires_after_long_and_swallows_release() {
  ButtonGesture gesture(25, 2000, 5000);
  gesture.begin(false, 0);
  const Sample samples[] = {
      {100, true},  {130, true},    // debounced down at 130
      {2140, true},                 // Long at 2 s
      {5100, true},                 // still under 5 s
      {5140, true},                 // VeryLong at 5 s
      {7000, true},                 // still held: no repeat
      {7100, false}, {7140, false}, // release is swallowed
  };
  ButtonEvent events[4];
  const size_t found = run(gesture, samples, 8, events, 4);
  TEST_ASSERT_EQUAL_size_t(2, found);
  TEST_ASSERT_TRUE(events[0] == ButtonEvent::Long);
  TEST_ASSERT_TRUE(events[1] == ButtonEvent::VeryLong);
}

static void test_gesture_held_at_boot_suppresses_very_long() {
  ButtonGesture gesture(25, 2000, 5000);
  gesture.begin(true, 0);
  const Sample samples[] = {
      {2500, true}, {6000, true},
      {6100, false}, {6140, false},
  };
  ButtonEvent events[4];
  TEST_ASSERT_EQUAL_size_t(0, run(gesture, samples, 4, events, 4));
}

// ----------------------------------------------------------------- idle timer

static void test_idle_timer_expires_at_five_minutes() {
  IdleTimer timer;
  timer.begin(1000, IdleTimer::kDefaultTimeoutMs);
  TEST_ASSERT_EQUAL_UINT32(300000U, timer.timeoutMs());
  TEST_ASSERT_FALSE(timer.isExpired(1000, false));
  TEST_ASSERT_FALSE(timer.isExpired(300999U, false));
  TEST_ASSERT_EQUAL_UINT32(1U, timer.remainingMs(300999U));
  TEST_ASSERT_TRUE(timer.isExpired(301000U, false));
  TEST_ASSERT_EQUAL_UINT32(0U, timer.remainingMs(301000U));
  TEST_ASSERT_EQUAL_UINT32(0U, timer.remainingMs(400000U));
}

static void test_idle_timer_resets_on_activity() {
  IdleTimer timer;
  timer.begin(0, 300000U);
  TEST_ASSERT_FALSE(timer.isExpired(299000U, false));
  timer.noteActivity(299000U);
  TEST_ASSERT_EQUAL_UINT32(300000U, timer.remainingMs(299000U));
  TEST_ASSERT_FALSE(timer.isExpired(598999U, false));
  TEST_ASSERT_TRUE(timer.isExpired(599000U, false));
}

static void test_idle_timer_respects_busy_and_inhibit() {
  IdleTimer timer;
  timer.begin(0, 60000U);
  // Busy holds off expiry even past the deadline; once clear it expires.
  TEST_ASSERT_FALSE(timer.isExpired(90000U, true));
  TEST_ASSERT_TRUE(timer.isExpired(90000U, false));

  timer.setEnabled(false);
  TEST_ASSERT_FALSE(timer.isExpired(90000U, false));
  TEST_ASSERT_EQUAL_UINT32(60000U, timer.remainingMs(90000U));
  timer.setEnabled(true);
  TEST_ASSERT_TRUE(timer.isExpired(90000U, false));

  // Zero timeout disables automatic expiry.
  timer.setTimeoutMs(0);
  TEST_ASSERT_FALSE(timer.isExpired(90000U, false));
}

static void test_idle_timer_survives_millis_wraparound() {
  IdleTimer timer;
  const uint32_t start = 0xFFFFFF00u;  // 256 ms before uint32_t wrap
  timer.begin(start, 1000U);
  TEST_ASSERT_FALSE(timer.isExpired(start + 999U, false));
  TEST_ASSERT_EQUAL_UINT32(1U, timer.remainingMs(start + 999U));
  TEST_ASSERT_TRUE(timer.isExpired(start + 1000U, false));
  TEST_ASSERT_EQUAL_UINT32(0U, timer.remainingMs(start + 1500U));
}

void runLocalTimeTests() {
  RUN_TEST(test_tz_accepts_real_rules);
  RUN_TEST(test_tz_rejects_bad_rules);
  RUN_TEST(test_tz_apply_rejects_invalid_and_keeps_state);

  RUN_TEST(test_offset_utc_is_zero);
  RUN_TEST(test_offset_eastern_follows_daylight_saving);
  RUN_TEST(test_offset_southern_hemisphere);
  RUN_TEST(test_offset_half_hour_zones);

  RUN_TEST(test_format_utc_offset);
  RUN_TEST(test_format_iso_local);
  RUN_TEST(test_format_iso_local_crosses_midnight);
  RUN_TEST(test_format_iso_local_rejects_bad_input);
  RUN_TEST(test_civil_from_epoch_offset_rolls_at_local_midnight);

  RUN_TEST(test_capture_paths_use_the_local_date);
  RUN_TEST(test_index_keeps_a_local_offset_timestamp);
  RUN_TEST(test_index_roundtrips_a_free_shot);
  RUN_TEST(test_index_still_parses_legacy_utc_timestamps);

  RUN_TEST(test_gesture_short_press_fires_on_release);
  RUN_TEST(test_gesture_short_press_waits_for_release);
  RUN_TEST(test_gesture_long_press_fires_once_and_swallows_release);
  RUN_TEST(test_gesture_ignores_contact_bounce);
  RUN_TEST(test_gesture_two_taps_are_two_shorts);
  RUN_TEST(test_gesture_held_at_boot_is_consumed);
  RUN_TEST(test_gesture_survives_millis_wraparound);
  RUN_TEST(test_gesture_very_long_press_fires_after_long_and_swallows_release);
  RUN_TEST(test_gesture_held_at_boot_suppresses_very_long);

  RUN_TEST(test_idle_timer_expires_at_five_minutes);
  RUN_TEST(test_idle_timer_resets_on_activity);
  RUN_TEST(test_idle_timer_respects_busy_and_inhibit);
  RUN_TEST(test_idle_timer_survives_millis_wraparound);
}
