#include <cstdio>
#include <cstdlib>
#include <string.h>

#include <unity.h>

#include "Arduino.h"
#include "capture_naming.h"
#include "gregorian.h"
#include "quest_store.h"
#include "text_wrap.h"

SerialStub Serial;

// Suites live in separate files so this file stays a table of contents.
void runWebCoreTests();
void runLocalTimeTests();
void runUpdateManifestTests();
void runQrTests();
void runVersionTests();
void runTimeSyncTests();

void setUp(void) {}
void tearDown(void) {}

// ---------------------------------------------------------------- gregorian

void test_leap_years() {
  TEST_ASSERT_TRUE(questcam::isLeapYear(2024));
  TEST_ASSERT_TRUE(questcam::isLeapYear(2000));
  TEST_ASSERT_FALSE(questcam::isLeapYear(1900));
  TEST_ASSERT_FALSE(questcam::isLeapYear(2023));
}

void test_days_in_month() {
  TEST_ASSERT_EQUAL_UINT8(31, questcam::daysInMonth(2026, 1));
  TEST_ASSERT_EQUAL_UINT8(28, questcam::daysInMonth(2026, 2));
  TEST_ASSERT_EQUAL_UINT8(29, questcam::daysInMonth(2024, 2));
  TEST_ASSERT_EQUAL_UINT8(30, questcam::daysInMonth(2026, 4));
  TEST_ASSERT_EQUAL_UINT8(0, questcam::daysInMonth(2026, 13));
}

void test_date_validation() {
  TEST_ASSERT_TRUE(questcam::isValidDate(2024, 2, 29));
  TEST_ASSERT_FALSE(questcam::isValidDate(2023, 2, 29));
  TEST_ASSERT_FALSE(questcam::isValidDate(2026, 4, 31));
  TEST_ASSERT_FALSE(questcam::isValidDate(2026, 1, 0));
  TEST_ASSERT_FALSE(questcam::isValidDate(0, 1, 1));
}

void test_day_of_year() {
  TEST_ASSERT_EQUAL_UINT16(1, questcam::computeDayOfYear(2026, 1, 1));
  TEST_ASSERT_EQUAL_UINT16(60, questcam::computeDayOfYear(2026, 3, 1));
  TEST_ASSERT_EQUAL_UINT16(61, questcam::computeDayOfYear(2024, 3, 1));
  TEST_ASSERT_EQUAL_UINT16(365, questcam::computeDayOfYear(2026, 12, 31));
  TEST_ASSERT_EQUAL_UINT16(366, questcam::computeDayOfYear(2024, 12, 31));
  TEST_ASSERT_EQUAL_UINT16(0, questcam::computeDayOfYear(2023, 2, 29));
}

void test_next_calendar_day() {
  uint16_t year = 2024;
  uint8_t month = 2;
  uint8_t day = 28;

  questcam::nextCalendarDay(year, month, day);
  TEST_ASSERT_EQUAL_UINT16(2024, year);
  TEST_ASSERT_EQUAL_UINT8(2, month);
  TEST_ASSERT_EQUAL_UINT8(29, day);

  questcam::nextCalendarDay(year, month, day);
  TEST_ASSERT_EQUAL_UINT16(2024, year);
  TEST_ASSERT_EQUAL_UINT8(3, month);
  TEST_ASSERT_EQUAL_UINT8(1, day);

  year = 2026;
  month = 12;
  day = 31;
  questcam::nextCalendarDay(year, month, day);
  TEST_ASSERT_EQUAL_UINT16(2027, year);
  TEST_ASSERT_EQUAL_UINT8(1, month);
  TEST_ASSERT_EQUAL_UINT8(1, day);
}

// ---------------------------------------------------------------- text wrap

void test_wrap_empty() {
  char lines[questcam::kMaxLines][questcam::kCharsPerLine + 1];
  TEST_ASSERT_EQUAL_INT(0, questcam::wrapText("", lines, questcam::kMaxLines));
  TEST_ASSERT_EQUAL_INT(
      0, questcam::wrapText(nullptr, lines, questcam::kMaxLines));
}

void test_wrap_short_line() {
  char lines[questcam::kMaxLines][questcam::kCharsPerLine + 1];
  const int count = questcam::wrapText("Find a strong shadow", lines,
                                       questcam::kMaxLines);
  TEST_ASSERT_EQUAL_INT(1, count);
  TEST_ASSERT_EQUAL_STRING("Find a strong shadow", lines[0]);
}

void test_wrap_respects_width() {
  char lines[questcam::kMaxLines][questcam::kCharsPerLine + 1];
  const int count = questcam::wrapText(
      "Look up at the sky or the ceiling and notice all the shapes", lines,
      questcam::kMaxLines);
  TEST_ASSERT_GREATER_THAN_INT(1, count);
  for (int i = 0; i < count; ++i) {
    TEST_ASSERT_LESS_OR_EQUAL_UINT(
        static_cast<unsigned>(questcam::kCharsPerLine), strlen(lines[i]));
  }
}

void test_wrap_explicit_newline() {
  char lines[questcam::kMaxLines][questcam::kCharsPerLine + 1];
  const int count =
      questcam::wrapText("one\ntwo", lines, questcam::kMaxLines);
  TEST_ASSERT_EQUAL_INT(2, count);
  TEST_ASSERT_EQUAL_STRING("one", lines[0]);
  TEST_ASSERT_EQUAL_STRING("two", lines[1]);
}

void test_wrap_exact_line_length() {
  char lines[questcam::kMaxLines][questcam::kCharsPerLine + 1];
  const int count = questcam::wrapText("123456789012345678901", lines,
                                       questcam::kMaxLines);
  TEST_ASSERT_EQUAL_INT(1, count);
  TEST_ASSERT_EQUAL_STRING("123456789012345678901", lines[0]);
}

void test_wrap_truncates_at_max_lines() {
  char lines[questcam::kMaxLines][questcam::kCharsPerLine + 1];
  const int count = questcam::wrapText(
      "aaaaa bbbbb ccccc ddddd eeeee fffff ggggg hhhhh iiiii jjjjj kkkkk "
      "lllll mmmmm nnnnn ooooo ppppp",
      lines, questcam::kMaxLines);
  TEST_ASSERT_EQUAL_INT(questcam::kMaxLines, count);
  TEST_ASSERT_EQUAL_STRING("aaaaa bbbbb ccccc", lines[0]);
}

void test_wrap_single_line_limit() {
  char lines[questcam::kMaxLines][questcam::kCharsPerLine + 1];
  const int count = questcam::wrapText("one two three four", lines, 1);
  TEST_ASSERT_EQUAL_INT(1, count);
  TEST_ASSERT_EQUAL_STRING("one two three four", lines[0]);
}

// ------------------------------------------------------------ capture naming

void test_capture_paths() {
  char jpg[64];
  char meta[64];
  questcam::buildCapturePaths("2026-10-12T00:00:00Z", 42, jpg, sizeof(jpg),
                              meta, sizeof(meta));
  TEST_ASSERT_EQUAL_STRING("/captures/capture_20261012_000042.jpg", jpg);
  TEST_ASSERT_EQUAL_STRING("/captures/capture_20261012_000042.json", meta);
}

void test_capture_paths_bad_prefix() {
  char jpg[64];
  char meta[64];
  questcam::buildCapturePaths("not-a-date", 7, jpg, sizeof(jpg), meta,
                              sizeof(meta));
  TEST_ASSERT_EQUAL_STRING("/captures/capture_00000000_000007.jpg", jpg);
  TEST_ASSERT_EQUAL_STRING("/captures/capture_00000000_000007.json", meta);
}

void test_capture_paths_non_digit_date() {
  char jpg[64];
  char meta[64];
  questcam::buildCapturePaths("2026-1a-12T00:00:00Z", 8, jpg, sizeof(jpg), meta,
                              sizeof(meta));
  TEST_ASSERT_EQUAL_STRING("/captures/capture_00000000_000008.jpg", jpg);
}

void test_capture_paths_invalid_calendar_date() {
  char jpg[64];
  char meta[64];
  questcam::buildCapturePaths("2023-02-29T00:00:00Z", 9, jpg, sizeof(jpg), meta,
                              sizeof(meta));
  TEST_ASSERT_EQUAL_STRING("/captures/capture_00000000_000009.jpg", jpg);
}

void test_capture_paths_null_timestamp() {
  char jpg[64];
  char meta[64];
  questcam::buildCapturePaths(nullptr, 1, jpg, sizeof(jpg), meta, sizeof(meta));
  TEST_ASSERT_EQUAL_STRING("/captures/capture_00000000_000001.jpg", jpg);
}

// ---------------------------------------------------------------- quest store

void test_quest_store_loads_json() {
  const char* json =
      "[{\"id\":\"q01\",\"prompt\":\"Find a strong shadow\"},"
      "{\"id\":\"q02\",\"prompt\":\"Shoot something blue\"}]";
  QuestStore store;
  TEST_ASSERT_TRUE(store.loadFromJson(json, strlen(json)));
  TEST_ASSERT_EQUAL_size_t(2, store.count());
  TEST_ASSERT_EQUAL_STRING("q01", store.questAt(0).id);
  TEST_ASSERT_EQUAL_STRING("Find a strong shadow", store.questAt(0).prompt);
  TEST_ASSERT_EQUAL_STRING("q02", store.questAt(1).id);
  TEST_ASSERT_EQUAL_STRING("Shoot something blue", store.questAt(1).prompt);
  TEST_ASSERT_EQUAL_STRING("q01", store.questForDay(1).id);
  TEST_ASSERT_EQUAL_STRING("q02", store.questForDay(2).id);
  TEST_ASSERT_EQUAL_STRING("q01", store.questForDay(3).id);
}

void test_quest_store_strings_survive_squatters() {
  const char* json =
      "[{\"id\":\"q01\",\"prompt\":\"Find a strong shadow\"},"
      "{\"id\":\"q02\",\"prompt\":\"Shoot something blue\"}]";
  QuestStore store;
  TEST_ASSERT_TRUE(store.loadFromJson(json, strlen(json)));

  // Churn the heap after load so stale pointers into the parser's temporary
  // document would be obvious if they had escaped.
  for (int i = 0; i < 32; ++i) {
    char* junk = new char[512];
    memset(junk, 0x5A, 512);
    delete[] junk;
  }
  TEST_ASSERT_EQUAL_STRING("Find a strong shadow", store.questAt(0).prompt);
  TEST_ASSERT_EQUAL_STRING("Shoot something blue", store.questAt(1).prompt);
}

void test_quest_store_skips_incomplete_entries() {
  const char* json =
      "[{\"id\":\"q01\"},{\"id\":\"q02\",\"prompt\":\"ok\"}]";
  QuestStore store;
  TEST_ASSERT_TRUE(store.loadFromJson(json, strlen(json)));
  TEST_ASSERT_EQUAL_size_t(1, store.count());
  TEST_ASSERT_EQUAL_STRING("q02", store.questAt(0).id);
  TEST_ASSERT_EQUAL_STRING("ok", store.questAt(0).prompt);
}

void test_quest_store_rejects_bad_json() {
  QuestStore store;
  TEST_ASSERT_FALSE(store.loadFromJson("not json", 8));
  TEST_ASSERT_FALSE(store.loadFromJson("[]", 2));
  TEST_ASSERT_FALSE(store.loadFromJson(nullptr, 0));
}

void test_season_calendar_helpers() {
  // The season-year that starts in March 2023 ends in February 2024, so it is
  // 366 days long. The one that starts in March 2024 ends in February 2025.
  TEST_ASSERT_EQUAL_UINT16(366, questcam::daysInSeasonYear(2023));
  TEST_ASSERT_EQUAL_UINT16(365, questcam::daysInSeasonYear(2024));
  TEST_ASSERT_EQUAL_UINT16(366, questcam::daysInSeasonYear(2019));
  TEST_ASSERT_EQUAL_UINT16(365, questcam::daysInSeasonYear(2020));

  struct Case {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint16_t expected;
  };
  const Case cases[] = {
      {2024, 3, 1, 0},    {2024, 12, 31, 305}, {2025, 3, 1, 0},
      {2025, 5, 31, 91},  {2025, 6, 1, 92},     {2025, 8, 31, 183},
      {2025, 9, 1, 184},  {2025, 11, 30, 274},  {2025, 12, 1, 275},
      {2025, 12, 31, 305}, {2026, 1, 1, 306},   {2026, 2, 28, 364},
      {2024, 2, 29, 365},
  };
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    TEST_ASSERT_EQUAL_UINT16(
        cases[i].expected,
        questcam::seasonDayIndex(cases[i].year, cases[i].month, cases[i].day));
  }
  TEST_ASSERT_EQUAL_UINT16(0, questcam::seasonDayIndex(2025, 2, 30));
}

void test_quest_store_parses_bias() {
  const char* json =
      "[{\"id\":\"a\",\"prompt\":\"P one\",\"bias\":\"spring\"},"
      "{\"id\":\"b\",\"prompt\":\"P two\"},"
      "{\"id\":\"c\",\"prompt\":\"P three\",\"bias\":\"AUTUMN\"},"
      "{\"id\":\"d\",\"prompt\":\"P four\",\"bias\":\"bogus\"}]";
  QuestStore store;
  TEST_ASSERT_TRUE(store.loadFromJson(json, strlen(json)));
  TEST_ASSERT_EQUAL_size_t(4, store.count());
  TEST_ASSERT_EQUAL_INT(static_cast<int>(QuestBias::Spring),
                        static_cast<int>(store.questAt(0).bias));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(QuestBias::Any),
                        static_cast<int>(store.questAt(1).bias));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(QuestBias::Autumn),
                        static_cast<int>(store.questAt(2).bias));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(QuestBias::Any),
                        static_cast<int>(store.questAt(3).bias));
}

// Builds a deterministic bank: `anyCount` unbiased prompts followed by
// `perSeason` prompts for each season. IDs are q001..; prompts are P001...
size_t appendSyntheticQuest(char* out, size_t capacity, size_t used, int index,
                            const char* bias) {
  char biasField[32] = {0};
  if (bias != nullptr) {
    snprintf(biasField, sizeof(biasField), ", \"bias\": \"%s\"", bias);
  }
  const int written = snprintf(
      out + used, capacity - used, "%s{\"id\":\"q%03d\",\"prompt\":\"P%03d\"%s}",
      used == 1 ? "" : ",", index, index, biasField);
  if (written < 0) {
    return used;
  }
  const size_t writtenSize = static_cast<size_t>(written);
  if (used + writtenSize >= capacity) {
    return capacity;
  }
  return used + writtenSize;
}

size_t buildSyntheticBank(char* out, size_t capacity, int anyCount,
                          int perSeason) {
  if (capacity < 2) {
    return 0;
  }
  size_t used = 0;
  out[used++] = '[';
  out[used] = '\0';
  int index = 0;
  for (int i = 0; i < anyCount; ++i) {
    ++index;
    used = appendSyntheticQuest(out, capacity, used, index, nullptr);
    if (used >= capacity) {
      return 0;
    }
  }
  static const char* kSeasons[4] = {"spring", "summer", "autumn", "winter"};
  for (int season = 0; season < 4; ++season) {
    for (int i = 0; i < perSeason; ++i) {
      ++index;
      used = appendSyntheticQuest(out, capacity, used, index, kSeasons[season]);
      if (used >= capacity) {
        return 0;
      }
    }
  }
  if (used + 2 > capacity) {
    return 0;
  }
  out[used++] = ']';
  out[used] = '\0';
  return used;
}

void test_quest_store_season_plan() {
  char json[32768];
  const size_t length = buildSyntheticBank(json, sizeof(json), 246, 30);
  TEST_ASSERT_TRUE(length > 0);

  QuestStore store;
  TEST_ASSERT_TRUE(store.loadFromJson(json, length));
  TEST_ASSERT_EQUAL_size_t(366, store.count());

  // Normal season-year: 2025-03-01 through 2026-02-28.
  bool seen[367] = {false};
  uint16_t year = 2025;
  uint8_t month = 3;
  uint8_t day = 1;
  int unique = 0;
  int spring = 0;
  int summer = 0;
  int autumn = 0;
  int winter = 0;
  for (int i = 0; i < 365; ++i) {
    const Quest& quest = store.questForDate(year, month, day);
    TEST_ASSERT_NOT_NULL(quest.id);
    const int index = std::atoi(quest.id + 1);
    TEST_ASSERT_TRUE(index >= 1 && index <= 366);
    TEST_ASSERT_FALSE(seen[index]);
    seen[index] = true;
    ++unique;

    if (month >= 3 && month <= 5) {
      TEST_ASSERT_TRUE(quest.bias == QuestBias::Any ||
                       quest.bias == QuestBias::Spring);
      if (quest.bias == QuestBias::Spring) {
        ++spring;
      }
    } else if (month >= 6 && month <= 8) {
      TEST_ASSERT_TRUE(quest.bias == QuestBias::Any ||
                       quest.bias == QuestBias::Summer);
      if (quest.bias == QuestBias::Summer) {
        ++summer;
      }
    } else if (month >= 9 && month <= 11) {
      TEST_ASSERT_TRUE(quest.bias == QuestBias::Any ||
                       quest.bias == QuestBias::Autumn);
      if (quest.bias == QuestBias::Autumn) {
        ++autumn;
      }
    } else {
      TEST_ASSERT_TRUE(quest.bias == QuestBias::Any ||
                       quest.bias == QuestBias::Winter);
      if (quest.bias == QuestBias::Winter) {
        ++winter;
      }
    }

    questcam::nextCalendarDay(year, month, day);
  }

  TEST_ASSERT_EQUAL_INT(365, unique);
  TEST_ASSERT_EQUAL_INT(30, spring);
  TEST_ASSERT_EQUAL_INT(30, summer);
  TEST_ASSERT_EQUAL_INT(30, autumn);
  TEST_ASSERT_EQUAL_INT(30, winter);

  // Same date + same bank must be stable, including across store instances.
  const char* first = store.questForDate(2025, 3, 1).id;
  TEST_ASSERT_EQUAL_STRING(first, store.questForDate(2025, 3, 1).id);
  QuestStore second;
  TEST_ASSERT_TRUE(second.loadFromJson(json, length));
  TEST_ASSERT_EQUAL_STRING(first, second.questForDate(2025, 3, 1).id);

  // A different season-year reshuffles at least some of the same dates.
  QuestStore third;
  TEST_ASSERT_TRUE(third.loadFromJson(json, length));
  int changed = 0;
  for (int i = 0; i < 30; ++i) {
    const char* a = store.questForDate(2025, 3, static_cast<uint8_t>(1 + i)).id;
    const char* b = third.questForDate(2024, 3, static_cast<uint8_t>(1 + i)).id;
    if (strcmp(a, b) != 0) {
      ++changed;
    }
  }
  TEST_ASSERT_GREATER_THAN_INT(0, changed);
}

void test_quest_store_season_plan_leap_year() {
  char json[32768];
  const size_t length = buildSyntheticBank(json, sizeof(json), 246, 30);
  TEST_ASSERT_TRUE(length > 0);

  QuestStore store;
  TEST_ASSERT_TRUE(store.loadFromJson(json, length));

  bool seen[367] = {false};
  uint16_t year = 2023;
  uint8_t month = 3;
  uint8_t day = 1;
  int unique = 0;
  for (int i = 0; i < 366; ++i) {
    const Quest& quest = store.questForDate(year, month, day);
    const int index = std::atoi(quest.id + 1);
    TEST_ASSERT_TRUE(index >= 1 && index <= 366);
    TEST_ASSERT_FALSE(seen[index]);
    seen[index] = true;
    ++unique;
    questcam::nextCalendarDay(year, month, day);
  }
  TEST_ASSERT_EQUAL_INT(366, unique);
  TEST_ASSERT_EQUAL_UINT16(2024, year);
  TEST_ASSERT_EQUAL_UINT8(3, month);
  TEST_ASSERT_EQUAL_UINT8(1, day);
  TEST_ASSERT_NOT_NULL(store.questForDate(2024, 2, 29).id);
}

void test_quest_store_southern_hemisphere() {
  char json[32768];
  const size_t length = buildSyntheticBank(json, sizeof(json), 246, 30);
  TEST_ASSERT_TRUE(length > 0);

  QuestStore store;
  TEST_ASSERT_TRUE(store.loadFromJson(json, length));
  store.setHemisphere(Hemisphere::South);

  // December-February is local summer in the south.
  uint16_t year = 2025;
  uint8_t month = 12;
  uint8_t day = 1;
  int summer = 0;
  for (int i = 0; i < 90; ++i) {
    const Quest& quest = store.questForDate(year, month, day);
    TEST_ASSERT_TRUE(quest.bias == QuestBias::Any ||
                     quest.bias == QuestBias::Summer);
    if (quest.bias == QuestBias::Summer) {
      ++summer;
    }
    questcam::nextCalendarDay(year, month, day);
  }
  TEST_ASSERT_EQUAL_INT(30, summer);
}

void test_quest_store_small_bank_plan() {
  char json[512];
  const size_t length = buildSyntheticBank(json, sizeof(json), 5, 0);
  TEST_ASSERT_TRUE(length > 0);

  QuestStore store;
  TEST_ASSERT_TRUE(store.loadFromJson(json, length));
  TEST_ASSERT_EQUAL_size_t(5, store.count());

  // A 5-prompt bank cannot fill a 92-day spring without repeating, but it must
  // cycle through all five rather than collapsing onto one prompt.
  bool seen[6] = {false};
  uint16_t year = 2025;
  uint8_t month = 3;
  uint8_t day = 1;
  for (int i = 0; i < 92; ++i) {
    const Quest& quest = store.questForDate(year, month, day);
    const int index = std::atoi(quest.id + 1);
    TEST_ASSERT_TRUE(index >= 1 && index <= 5);
    seen[index] = true;
    questcam::nextCalendarDay(year, month, day);
  }
  for (int i = 1; i <= 5; ++i) {
    TEST_ASSERT_TRUE(seen[i]);
  }
  TEST_ASSERT_NOT_NULL(store.questForDate(2024, 2, 29).id);
}

int main(int argc, char** argv) {
  (void)argc;
  (void)argv;
  UNITY_BEGIN();
  RUN_TEST(test_leap_years);
  RUN_TEST(test_days_in_month);
  RUN_TEST(test_date_validation);
  RUN_TEST(test_day_of_year);
  RUN_TEST(test_next_calendar_day);
  RUN_TEST(test_wrap_empty);
  RUN_TEST(test_wrap_short_line);
  RUN_TEST(test_wrap_respects_width);
  RUN_TEST(test_wrap_explicit_newline);
  RUN_TEST(test_wrap_exact_line_length);
  RUN_TEST(test_wrap_truncates_at_max_lines);
  RUN_TEST(test_wrap_single_line_limit);
  RUN_TEST(test_capture_paths);
  RUN_TEST(test_capture_paths_bad_prefix);
  RUN_TEST(test_capture_paths_non_digit_date);
  RUN_TEST(test_capture_paths_invalid_calendar_date);
  RUN_TEST(test_capture_paths_null_timestamp);
  RUN_TEST(test_quest_store_loads_json);
  RUN_TEST(test_quest_store_strings_survive_squatters);
  RUN_TEST(test_quest_store_skips_incomplete_entries);
  RUN_TEST(test_quest_store_rejects_bad_json);
  RUN_TEST(test_season_calendar_helpers);
  RUN_TEST(test_quest_store_parses_bias);
  RUN_TEST(test_quest_store_season_plan);
  RUN_TEST(test_quest_store_season_plan_leap_year);
  RUN_TEST(test_quest_store_southern_hemisphere);
  RUN_TEST(test_quest_store_small_bank_plan);
  runWebCoreTests();
  runLocalTimeTests();
  runUpdateManifestTests();
  runQrTests();
  runVersionTests();
  runTimeSyncTests();
  return UNITY_END();
}
