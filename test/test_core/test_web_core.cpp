#include <stdio.h>
#include <string.h>

#include <unity.h>

#include "capture_index.h"
#include "device_api_logic.h"
#include "iso_time.h"
#include "jpeg_exif.h"
#include "net_profiles.h"
#include "net_select.h"
#include "path_safety.h"

using namespace questcam;

// ---------------------------------------------------------------- iso_time

static void test_iso_days_from_civil() {
  TEST_ASSERT_EQUAL_INT64(0, daysFromCivil(1970, 1, 1));
  TEST_ASSERT_EQUAL_INT64(11017, daysFromCivil(2000, 3, 1));
  TEST_ASSERT_EQUAL_INT64(20738, daysFromCivil(2026, 10, 12));
}

static void test_iso_civil_from_days() {
  int64_t year = 0;
  unsigned month = 0;
  unsigned day = 0;

  civilFromDays(0, year, month, day);
  TEST_ASSERT_EQUAL_INT64(1970, year);
  TEST_ASSERT_EQUAL_UINT(1, month);
  TEST_ASSERT_EQUAL_UINT(1, day);

  civilFromDays(20738, year, month, day);
  TEST_ASSERT_EQUAL_INT64(2026, year);
  TEST_ASSERT_EQUAL_UINT(10, month);
  TEST_ASSERT_EQUAL_UINT(12, day);

  const int64_t leap = daysFromCivil(2024, 2, 29);
  civilFromDays(leap, year, month, day);
  TEST_ASSERT_EQUAL_INT64(2024, year);
  TEST_ASSERT_EQUAL_UINT(2, month);
  TEST_ASSERT_EQUAL_UINT(29, day);
}

static void test_iso_civil_from_epoch() {
  CivilTime time;
  TEST_ASSERT_TRUE(civilFromEpoch(1791829445U, time));
  TEST_ASSERT_EQUAL_UINT16(2026, time.year);
  TEST_ASSERT_EQUAL_UINT8(10, time.month);
  TEST_ASSERT_EQUAL_UINT8(12, time.day);
  TEST_ASSERT_EQUAL_UINT8(18, time.hour);
  TEST_ASSERT_EQUAL_UINT8(24, time.minute);
  TEST_ASSERT_EQUAL_UINT8(5, time.second);
}

static void test_iso_format() {
  char buffer[32];
  TEST_ASSERT_EQUAL_size_t(20, formatIso8601(1791829445U, buffer, sizeof(buffer)));
  TEST_ASSERT_EQUAL_STRING("2026-10-12T18:24:05Z", buffer);

  // Too small for 20 characters + NUL.
  TEST_ASSERT_EQUAL_size_t(0, formatIso8601(1791829445U, buffer, 20));
  TEST_ASSERT_EQUAL_size_t(20, formatIso8601(1791829445U, buffer, 21));
}

static void test_iso_bounds() {
  TEST_ASSERT_FALSE(isPlausibleEpoch(1577836799U));  // 2019-12-31T23:59:59Z
  TEST_ASSERT_TRUE(isPlausibleEpoch(1577836800U));   // 2020-01-01T00:00:00Z
  TEST_ASSERT_TRUE(isPlausibleEpoch(4133980799U));   // 2100-12-31T23:59:59Z
  TEST_ASSERT_FALSE(isPlausibleEpoch(4133980800U));  // 2101-01-01T00:00:00Z

  char buffer[32];
  TEST_ASSERT_EQUAL_size_t(0, formatIso8601(4133980800U, buffer, sizeof(buffer)));
}

// ---------------------------------------------------------------- profiles

static const char* kVersionedProfiles =
    "{\"v\":1,\"last_good\":\"HomeBase\",\"nets\":["
    "{\"ssid\":\"HomeBase\",\"pass\":\"hunter22\",\"prio\":0,\"hidden\":false},"
    "{\"ssid\":\"Phone\",\"pass\":\"hotspot1\",\"prio\":1,\"hidden\":false}]}";

static void test_profiles_parse_versioned() {
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.fromJson(kVersionedProfiles,
                                     strlen(kVersionedProfiles)));
  TEST_ASSERT_EQUAL_size_t(2, profiles.count());
  TEST_ASSERT_EQUAL_STRING("HomeBase", profiles.at(0)->ssid);
  TEST_ASSERT_EQUAL_STRING("hunter22", profiles.at(0)->passphrase);
  TEST_ASSERT_EQUAL_UINT8(0, profiles.at(0)->priority);
  TEST_ASSERT_EQUAL_STRING("Phone", profiles.at(1)->ssid);
  TEST_ASSERT_EQUAL_UINT8(1, profiles.at(1)->priority);
  TEST_ASSERT_EQUAL_STRING("HomeBase", profiles.lastGood());
    }

static void test_profiles_migrates_bare_array_and_sorts() {
  const char* json =
      "[{\"ssid\":\"A\",\"pass\":\"aaaaaaaa\",\"prio\":5},"
      "{\"ssid\":\"B\",\"pass\":\"bbbbbbbb\",\"prio\":1}]";
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.fromJson(json, strlen(json)));
  TEST_ASSERT_EQUAL_size_t(2, profiles.count());
  TEST_ASSERT_EQUAL_STRING("B", profiles.at(0)->ssid);
  TEST_ASSERT_EQUAL_STRING("A", profiles.at(1)->ssid);
  TEST_ASSERT_EQUAL_UINT8(0, profiles.at(0)->priority);
  TEST_ASSERT_EQUAL_UINT8(1, profiles.at(1)->priority);
}

static void test_profiles_add_replaces_duplicate() {
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.add("HomeBase", "hunter22", false));
  TEST_ASSERT_TRUE(profiles.add("Phone", "hotspot1", false));
  TEST_ASSERT_TRUE(profiles.add("HomeBase", "newpass", true));
  TEST_ASSERT_EQUAL_size_t(2, profiles.count());
  const WifiProfile* home = profiles.find("HomeBase");
  TEST_ASSERT_NOT_NULL(home);
  TEST_ASSERT_EQUAL_STRING("newpass", home->passphrase);
  TEST_ASSERT_TRUE(home->hidden);
  TEST_ASSERT_EQUAL_UINT8(0, home->priority);
}

static void test_profiles_cap() {
  NetProfiles profiles;
  char ssid[16];
  char pass[16];
  for (size_t i = 0; i < kMaxWifiProfiles; ++i) {
    snprintf(ssid, sizeof(ssid), "net%02u", static_cast<unsigned>(i));
    snprintf(pass, sizeof(pass), "password%02u", static_cast<unsigned>(i));
    TEST_ASSERT_TRUE(profiles.add(ssid, pass, false));
  }
  TEST_ASSERT_EQUAL_size_t(kMaxWifiProfiles, profiles.count());
  TEST_ASSERT_FALSE(profiles.add("overflow", "password", false));
}

static void test_profiles_rejects_bad_input() {
  NetProfiles profiles;
  TEST_ASSERT_FALSE(profiles.add("", "password", false));
  TEST_ASSERT_FALSE(profiles.add(nullptr, "password", false));
  TEST_ASSERT_FALSE(profiles.add("ssid", nullptr, false));

  char longSsid[kSsidMaxBytes + 2];
  memset(longSsid, 'a', sizeof(longSsid) - 1);
  longSsid[sizeof(longSsid) - 1] = '\0';
  TEST_ASSERT_FALSE(profiles.add(longSsid, "password", false));

  char longPass[kPassphraseMaxBytes + 2];
  memset(longPass, 'b', sizeof(longPass) - 1);
  longPass[sizeof(longPass) - 1] = '\0';
  TEST_ASSERT_FALSE(profiles.add("ssid", longPass, false));

  // An empty passphrase is an open network and is allowed.
  TEST_ASSERT_TRUE(profiles.add("OpenCafe", "", false));
}

static void test_profiles_reorder() {
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.add("A", "aaaaaaaa", false));
  TEST_ASSERT_TRUE(profiles.add("B", "bbbbbbbb", false));
  TEST_ASSERT_TRUE(profiles.add("C", "cccccccc", false));

  const char* order[] = {"C", "A", "B"};
  TEST_ASSERT_TRUE(profiles.reorder(order, 3));
  TEST_ASSERT_EQUAL_STRING("C", profiles.at(0)->ssid);
  TEST_ASSERT_EQUAL_UINT8(0, profiles.at(0)->priority);
  TEST_ASSERT_EQUAL_STRING("A", profiles.at(1)->ssid);
  TEST_ASSERT_EQUAL_UINT8(1, profiles.at(1)->priority);

  const char* badOrder[] = {"C", "A", "Z"};
  TEST_ASSERT_FALSE(profiles.reorder(badOrder, 3));
  TEST_ASSERT_EQUAL_STRING("C", profiles.at(0)->ssid);
}

static void test_profiles_remove_prunes_last_good() {
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.fromJson(kVersionedProfiles,
                                     strlen(kVersionedProfiles)));
  TEST_ASSERT_TRUE(profiles.remove("HomeBase"));
  TEST_ASSERT_EQUAL_size_t(1, profiles.count());
  TEST_ASSERT_EQUAL_STRING("Phone", profiles.at(0)->ssid);
  TEST_ASSERT_EQUAL_UINT8(0, profiles.at(0)->priority);
  TEST_ASSERT_EQUAL_STRING("", profiles.lastGood());
}

static void test_profiles_last_good_must_exist() {
  const char* json =
      "{\"v\":1,\"last_good\":\"Ghost\",\"nets\":["
      "{\"ssid\":\"A\",\"pass\":\"aaaaaaaa\"}]}";
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.fromJson(json, strlen(json)));
  TEST_ASSERT_EQUAL_STRING("", profiles.lastGood());
}

static void test_profiles_roundtrip() {
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.fromJson(kVersionedProfiles,
                                     strlen(kVersionedProfiles)));
  TEST_ASSERT_TRUE(profiles.setLastGood("Phone"));

  char buffer[1024];
  const size_t length = profiles.toJson(buffer, sizeof(buffer));
  TEST_ASSERT_GREATER_THAN_size_t(0, length);

  NetProfiles parsed;
  TEST_ASSERT_TRUE(parsed.fromJson(buffer, length));
  TEST_ASSERT_EQUAL_size_t(2, parsed.count());
  TEST_ASSERT_EQUAL_STRING("Phone", parsed.lastGood());
  TEST_ASSERT_EQUAL_STRING("HomeBase", parsed.at(0)->ssid);
  TEST_ASSERT_EQUAL_STRING("hunter22", parsed.at(0)->passphrase);
}

static void test_profiles_roundtrip_prompt_escaping() {
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.add("Quote\"Net", "pass\\word", false));

  char buffer[512];
  const size_t length = profiles.toJson(buffer, sizeof(buffer));
  TEST_ASSERT_GREATER_THAN_size_t(0, length);

  NetProfiles parsed;
  TEST_ASSERT_TRUE(parsed.fromJson(buffer, length));
  TEST_ASSERT_EQUAL_STRING("Quote\"Net", parsed.at(0)->ssid);
  TEST_ASSERT_EQUAL_STRING("pass\\word", parsed.at(0)->passphrase);
}

static void test_profiles_invalid_json_keeps_state() {
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.add("Keep", "password", false));

  TEST_ASSERT_FALSE(profiles.fromJson("not json", 8));
  TEST_ASSERT_FALSE(profiles.fromJson("{}", 2));
  TEST_ASSERT_FALSE(profiles.fromJson("[]", 2));
  TEST_ASSERT_FALSE(profiles.fromJson(nullptr, 0));

  TEST_ASSERT_EQUAL_size_t(1, profiles.count());
  TEST_ASSERT_EQUAL_STRING("Keep", profiles.at(0)->ssid);
}

// ---------------------------------------------------------------- selection

static VisibleNetwork visibleNetwork(const char* ssid) {
  VisibleNetwork network;
  memset(&network, 0, sizeof(network));
  snprintf(network.ssid, sizeof(network.ssid), "%s", ssid);
  network.rssi = -50;
  network.authMode = 3;
  return network;
}

static void test_select_follows_priority() {
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.add("Home", "homepass", false));
  TEST_ASSERT_TRUE(profiles.add("Phone", "phonepass", false));

  VisibleNetwork visible[] = {visibleNetwork("Phone")};
  NetworkCandidate candidates[kMaxCandidates];
  const size_t count =
      selectCandidates(profiles, visible, 1, candidates, kMaxCandidates);
  TEST_ASSERT_EQUAL_size_t(1, count);
  TEST_ASSERT_EQUAL_STRING("Phone", candidates[0].ssid);
}

static void test_select_last_good_first() {
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.add("Home", "homepass", false));
  TEST_ASSERT_TRUE(profiles.add("Phone", "phonepass", false));
  TEST_ASSERT_TRUE(profiles.setLastGood("Phone"));

  VisibleNetwork visible[] = {visibleNetwork("Home"), visibleNetwork("Phone")};
  NetworkCandidate candidates[kMaxCandidates];
  const size_t count =
      selectCandidates(profiles, visible, 2, candidates, kMaxCandidates);
  TEST_ASSERT_EQUAL_size_t(2, count);
  TEST_ASSERT_EQUAL_STRING("Phone", candidates[0].ssid);
  TEST_ASSERT_EQUAL_STRING("Home", candidates[1].ssid);
}

static void test_select_hidden_last() {
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.add("Home", "homepass", false));
  TEST_ASSERT_TRUE(profiles.add("Hidden", "hiddenpass", true));

  VisibleNetwork visible[] = {visibleNetwork("Home")};
  NetworkCandidate candidates[kMaxCandidates];
  const size_t count =
      selectCandidates(profiles, visible, 1, candidates, kMaxCandidates);
  TEST_ASSERT_EQUAL_size_t(2, count);
  TEST_ASSERT_EQUAL_STRING("Home", candidates[0].ssid);
  TEST_ASSERT_EQUAL_STRING("Hidden", candidates[1].ssid);
  TEST_ASSERT_TRUE(candidates[1].hidden);
}

static void test_select_respects_max_out() {
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.add("A", "aaaaaaaa", false));
  TEST_ASSERT_TRUE(profiles.add("B", "bbbbbbbb", false));
  VisibleNetwork visible[] = {visibleNetwork("A"), visibleNetwork("B")};
  NetworkCandidate candidates[kMaxCandidates];
  TEST_ASSERT_EQUAL_size_t(1, selectCandidates(profiles, visible, 2, candidates, 1));
  TEST_ASSERT_EQUAL_STRING("A", candidates[0].ssid);
}

static void test_select_no_match() {
  NetProfiles profiles;
  TEST_ASSERT_TRUE(profiles.add("Home", "homepass", false));
  VisibleNetwork visible[] = {visibleNetwork("Other")};
  NetworkCandidate candidates[kMaxCandidates];
  TEST_ASSERT_EQUAL_size_t(0,
                           selectCandidates(profiles, visible, 1, candidates, 3));
  TEST_ASSERT_EQUAL_size_t(0, selectCandidates(profiles, nullptr, 0, candidates, 3));
  TEST_ASSERT_EQUAL_size_t(0, selectCandidates(profiles, visible, 1, nullptr, 3));
}

// ---------------------------------------------------------------- paths

static void test_path_sanitize() {
  char out[kMaxStaticPathBytes + 1];

  TEST_ASSERT_TRUE(sanitizeStaticPath("/", out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("/index.html", out);

  TEST_ASSERT_TRUE(sanitizeStaticPath("/app.js", out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("/app.js", out);

  TEST_ASSERT_TRUE(sanitizeStaticPath("/a//b", out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("/a/b", out);

  TEST_ASSERT_TRUE(sanitizeStaticPath("/dir/", out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("/dir/index.html", out);

  TEST_ASSERT_TRUE(sanitizeStaticPath("/captures/capture_1.jpg", out,
                                      sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("/captures/capture_1.jpg", out);
}

static void test_path_rejects_unsafe() {
  char out[kMaxStaticPathBytes + 1];

  TEST_ASSERT_FALSE(sanitizeStaticPath("/../etc/passwd", out, sizeof(out)));
  TEST_ASSERT_FALSE(sanitizeStaticPath("/a/../b", out, sizeof(out)));
  TEST_ASSERT_FALSE(sanitizeStaticPath("/a\\b", out, sizeof(out)));
  TEST_ASSERT_FALSE(sanitizeStaticPath("/a:b", out, sizeof(out)));
  TEST_ASSERT_FALSE(sanitizeStaticPath("/a b", out, sizeof(out)));
  TEST_ASSERT_FALSE(sanitizeStaticPath("app.js", out, sizeof(out)));
  TEST_ASSERT_FALSE(sanitizeStaticPath("", out, sizeof(out)));
  TEST_ASSERT_FALSE(sanitizeStaticPath(nullptr, out, sizeof(out)));

  char longPath[kMaxStaticPathBytes + 4];
  memset(longPath, 'a', sizeof(longPath) - 1);
  longPath[0] = '/';
  longPath[sizeof(longPath) - 1] = '\0';
  TEST_ASSERT_FALSE(sanitizeStaticPath(longPath, out, sizeof(out)));

  TEST_ASSERT_TRUE(sanitizeStaticPath("/a/b", out, sizeof(out)));
  char small[4];
  TEST_ASSERT_FALSE(sanitizeStaticPath("/a/b", small, sizeof(small)));
}

static void test_path_content_types() {
  TEST_ASSERT_EQUAL_STRING("text/html", contentTypeForPath("/index.html"));
  TEST_ASSERT_EQUAL_STRING("text/javascript", contentTypeForPath("/app.JS"));
  TEST_ASSERT_EQUAL_STRING("application/json", contentTypeForPath("/a.json"));
  TEST_ASSERT_EQUAL_STRING("image/jpeg", contentTypeForPath("/a.jpeg"));
  TEST_ASSERT_EQUAL_STRING("image/svg+xml", contentTypeForPath("/i.svg"));
  TEST_ASSERT_EQUAL_STRING("application/x-gzip", contentTypeForPath("/a.gz"));
  TEST_ASSERT_EQUAL_STRING("application/octet-stream",
                           contentTypeForPath("/a.bin"));
  TEST_ASSERT_EQUAL_STRING("application/octet-stream", contentTypeForPath("/a"));
  TEST_ASSERT_EQUAL_STRING("application/octet-stream", contentTypeForPath(nullptr));
}


// ---------------------------------------------------------- device_api_logic

static void test_capture_stem_validation() {
  TEST_ASSERT_TRUE(questcam::isValidCaptureStem("capture_20261012_000042"));
  TEST_ASSERT_TRUE(questcam::isValidCaptureStem("a"));
  TEST_ASSERT_TRUE(questcam::isValidCaptureStem("-_-"));

  TEST_ASSERT_FALSE(questcam::isValidCaptureStem(nullptr));
  TEST_ASSERT_FALSE(questcam::isValidCaptureStem(""));
  TEST_ASSERT_FALSE(questcam::isValidCaptureStem("a/b"));
  TEST_ASSERT_FALSE(questcam::isValidCaptureStem("a.b"));
  TEST_ASSERT_FALSE(questcam::isValidCaptureStem("a b"));
  TEST_ASSERT_FALSE(questcam::isValidCaptureStem("a\\b"));
  TEST_ASSERT_FALSE(questcam::isValidCaptureStem("a:b"));

  char tooLong[questcam::kCaptureStemMaxBytes + 2];
  memset(tooLong, 'a', sizeof(tooLong) - 1);
  tooLong[sizeof(tooLong) - 1] = '\0';
  TEST_ASSERT_FALSE(questcam::isValidCaptureStem(tooLong));
}

static void test_capture_argument_parsing() {
  char stem[questcam::kCaptureStemMaxBytes + 1];
  TEST_ASSERT_TRUE(questcam::parseCaptureArgument(
      "capture_20261012_000042.jpg", stem, sizeof(stem)));
  TEST_ASSERT_EQUAL_STRING("capture_20261012_000042", stem);

  TEST_ASSERT_FALSE(questcam::parseCaptureArgument("capture_1.png", stem,
                                                   sizeof(stem)));
  TEST_ASSERT_FALSE(questcam::parseCaptureArgument(".jpg", stem, sizeof(stem)));
  TEST_ASSERT_FALSE(questcam::parseCaptureArgument("a.jpg/", stem, sizeof(stem)));
  TEST_ASSERT_FALSE(questcam::parseCaptureArgument("a/b.jpg", stem,
                                                   sizeof(stem)));
  TEST_ASSERT_FALSE(questcam::parseCaptureArgument(nullptr, stem, sizeof(stem)));

  char small[4];
  TEST_ASSERT_FALSE(questcam::parseCaptureArgument("capture_1.jpg", small,
                                                   sizeof(small)));
  TEST_ASSERT_FALSE(questcam::parseCaptureArgument("capture_1.jpg", nullptr, 0));
}

static void test_capture_limit_clamping() {
  TEST_ASSERT_EQUAL_size_t(24, questcam::clampCaptureLimit(0, 24, 24));
  TEST_ASSERT_EQUAL_size_t(5, questcam::clampCaptureLimit(5, 24, 24));
  TEST_ASSERT_EQUAL_size_t(24, questcam::clampCaptureLimit(999, 24, 24));
  TEST_ASSERT_EQUAL_size_t(10, questcam::clampCaptureLimit(-1, 10, 24));
  TEST_ASSERT_EQUAL_size_t(0, questcam::clampCaptureLimit(5, 24, 0));
}

// ---------------------------------------------------------------- index

static CaptureIndexEntry makeEntry(const char* id) {
  CaptureIndexEntry entry;
  memset(&entry, 0, sizeof(entry));
  snprintf(entry.id, sizeof(entry.id), "%s", id);
  snprintf(entry.questId, sizeof(entry.questId), "q01");
  snprintf(entry.prompt, sizeof(entry.prompt), "Find a strong shadow");
  snprintf(entry.capturedAt, sizeof(entry.capturedAt), "2026-10-12T18:24:05Z");
  snprintf(entry.timeSource, sizeof(entry.timeSource), "ntp");
  entry.bytes = 48213;
  return entry;
}

static void test_index_line_roundtrip() {
  CaptureIndexEntry entry = makeEntry("capture_20261012_000042");
  snprintf(entry.prompt, sizeof(entry.prompt), "He said \"hi\"\\nline break");

  char line[kIndexLineMax];
  const size_t length = formatIndexLine(entry, line, sizeof(line));
  TEST_ASSERT_GREATER_THAN_size_t(0, length);
  TEST_ASSERT_EQUAL_CHAR('\n', line[length - 1]);

  CaptureIndexEntry parsed;
  TEST_ASSERT_TRUE(parseIndexLine(line, length, parsed));
  TEST_ASSERT_EQUAL_STRING(entry.id, parsed.id);
  TEST_ASSERT_EQUAL_STRING(entry.questId, parsed.questId);
  TEST_ASSERT_EQUAL_STRING(entry.prompt, parsed.prompt);
  TEST_ASSERT_EQUAL_STRING(entry.capturedAt, parsed.capturedAt);
  TEST_ASSERT_EQUAL_STRING(entry.timeSource, parsed.timeSource);
  TEST_ASSERT_EQUAL_UINT32(entry.bytes, parsed.bytes);
}

static void test_index_line_rejects_malformed() {
  CaptureIndexEntry parsed;
  TEST_ASSERT_FALSE(parseIndexLine("not json", 8, parsed));
  TEST_ASSERT_FALSE(parseIndexLine("{}", 2, parsed));
  TEST_ASSERT_FALSE(parseIndexLine("", 0, parsed));
  TEST_ASSERT_FALSE(parseIndexLine(nullptr, 4, parsed));

  char longLine[kIndexLineMax + 8];
  memset(longLine, 'x', sizeof(longLine) - 1);
  longLine[sizeof(longLine) - 1] = '\0';
  TEST_ASSERT_FALSE(parseIndexLine(longLine, strlen(longLine), parsed));

  TEST_ASSERT_FALSE(formatIndexLine(makeEntry("x"), nullptr, 0));
}

struct LineArray {
  const char* const* lines;
  size_t count;
  size_t index;
};

static bool lineArrayReset(void* context) {
  static_cast<LineArray*>(context)->index = 0;
  return true;
}

static bool lineArrayNext(void* context, const char*& line, size_t& length) {
  LineArray* array = static_cast<LineArray*>(context);
  if (array->index >= array->count) {
    return false;
  }
  line = array->lines[array->index++];
  length = strlen(line);
  return true;
}

static void test_index_paging() {
  const char* ids[] = {"a", "b", "c", "d", "e"};
  char storage[5][kIndexLineMax];
  const char* lines[5];
  for (size_t i = 0; i < 5; ++i) {
    const size_t length =
        formatIndexLine(makeEntry(ids[i]), storage[i], sizeof(storage[i]));
    TEST_ASSERT_GREATER_THAN_size_t(0, length);
    lines[i] = storage[i];
  }

  LineArray array{lines, 5, 0};
  IndexReader reader{&array, lineArrayReset, lineArrayNext};
  CapturePage page;

  TEST_ASSERT_EQUAL_size_t(2, pageIndex(reader, 2, "", page));
  TEST_ASSERT_EQUAL_STRING("e", page.items[0].id);
  TEST_ASSERT_EQUAL_STRING("d", page.items[1].id);
  TEST_ASSERT_EQUAL_STRING("d", page.next);

  TEST_ASSERT_EQUAL_size_t(2, pageIndex(reader, 2, page.next, page));
  TEST_ASSERT_EQUAL_STRING("c", page.items[0].id);
  TEST_ASSERT_EQUAL_STRING("b", page.items[1].id);
  TEST_ASSERT_EQUAL_STRING("b", page.next);

  TEST_ASSERT_EQUAL_size_t(1, pageIndex(reader, 2, page.next, page));
  TEST_ASSERT_EQUAL_STRING("a", page.items[0].id);
  TEST_ASSERT_EQUAL_STRING("", page.next);

  TEST_ASSERT_EQUAL_size_t(0, pageIndex(reader, 2, "missing", page));

  // A single page shorter than the limit finishes immediately.
  TEST_ASSERT_EQUAL_size_t(5, pageIndex(reader, 10, "", page));
  TEST_ASSERT_EQUAL_STRING("e", page.items[0].id);
  TEST_ASSERT_EQUAL_STRING("a", page.items[4].id);
  TEST_ASSERT_EQUAL_STRING("", page.next);

  // Limit is clamped rather than overflowed.
  TEST_ASSERT_EQUAL_size_t(5, pageIndex(reader, 999, "", page));
}

// ---------------------------------------------------------------- jpeg exif

static void test_exif_orientation_segment_bytes() {
  uint8_t out[kExifOrientationSegmentBytes];
  TEST_ASSERT_EQUAL_size_t(kExifOrientationSegmentBytes,
                           buildExifOrientationSegment(6, out, sizeof(out)));

  const uint8_t expected[kExifOrientationSegmentBytes] = {
      0xFF, 0xE1, 0x00, 0x22, 'E', 'x', 'i', 'f', 0x00, 0x00,
      'I', 'I', 0x2A, 0x00, 0x08, 0x00, 0x00, 0x00,
      0x01, 0x00,
      0x12, 0x01, 0x03, 0x00, 0x01, 0x00, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00,
      0x00, 0x00, 0x00, 0x00,
  };
  TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, out, kExifOrientationSegmentBytes);

  // The APP1 length field counts everything after the FF E1 marker.
  TEST_ASSERT_EQUAL_UINT8(kExifOrientationSegmentBytes - 2, out[3]);
}

static void test_exif_orientation_value_is_written() {
  uint8_t out[kExifOrientationSegmentBytes];
  TEST_ASSERT_EQUAL_size_t(kExifOrientationSegmentBytes,
                           buildExifOrientationSegment(1, out, sizeof(out)));
  TEST_ASSERT_EQUAL_UINT8(1, out[28]);
  TEST_ASSERT_EQUAL_size_t(kExifOrientationSegmentBytes,
                           buildExifOrientationSegment(8, out, sizeof(out)));
  TEST_ASSERT_EQUAL_UINT8(8, out[28]);
}

static void test_exif_orientation_rejects_bad_input() {
  uint8_t out[kExifOrientationSegmentBytes];
  TEST_ASSERT_EQUAL_size_t(0, buildExifOrientationSegment(0, out, sizeof(out)));
  TEST_ASSERT_EQUAL_size_t(0, buildExifOrientationSegment(9, out, sizeof(out)));
  TEST_ASSERT_EQUAL_size_t(
      0, buildExifOrientationSegment(6, out, kExifOrientationSegmentBytes - 1));
  TEST_ASSERT_EQUAL_size_t(0, buildExifOrientationSegment(6, nullptr, 64));
}

void runWebCoreTests() {
  RUN_TEST(test_exif_orientation_segment_bytes);
  RUN_TEST(test_exif_orientation_value_is_written);
  RUN_TEST(test_exif_orientation_rejects_bad_input);

  RUN_TEST(test_iso_days_from_civil);
  RUN_TEST(test_iso_civil_from_days);
  RUN_TEST(test_iso_civil_from_epoch);
  RUN_TEST(test_iso_format);
  RUN_TEST(test_iso_bounds);

  RUN_TEST(test_profiles_parse_versioned);
  RUN_TEST(test_profiles_migrates_bare_array_and_sorts);
  RUN_TEST(test_profiles_add_replaces_duplicate);
  RUN_TEST(test_profiles_cap);
  RUN_TEST(test_profiles_rejects_bad_input);
  RUN_TEST(test_profiles_reorder);
  RUN_TEST(test_profiles_remove_prunes_last_good);
  RUN_TEST(test_profiles_last_good_must_exist);
  RUN_TEST(test_profiles_roundtrip);
  RUN_TEST(test_profiles_roundtrip_prompt_escaping);
  RUN_TEST(test_profiles_invalid_json_keeps_state);

  RUN_TEST(test_select_follows_priority);
  RUN_TEST(test_select_last_good_first);
  RUN_TEST(test_select_hidden_last);
  RUN_TEST(test_select_respects_max_out);
  RUN_TEST(test_select_no_match);

  RUN_TEST(test_path_sanitize);
  RUN_TEST(test_path_rejects_unsafe);
  RUN_TEST(test_path_content_types);

  RUN_TEST(test_capture_stem_validation);
  RUN_TEST(test_capture_argument_parsing);
  RUN_TEST(test_capture_limit_clamping);

  RUN_TEST(test_index_line_roundtrip);
  RUN_TEST(test_index_line_rejects_malformed);
  RUN_TEST(test_index_paging);
}
