#include <string.h>

#include <unity.h>

#include "update_manifest.h"

static void test_normalize_base_url() {
  char out[questcam::kUpdateUrlMax + 1];
  TEST_ASSERT_TRUE(
      questcam::normalizeBaseUrl(" https://host/questcam/ ", out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("https://host/questcam", out);

  TEST_ASSERT_TRUE(
      questcam::normalizeBaseUrl("http://192.168.1.10:8080/ota", out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("http://192.168.1.10:8080/ota", out);

  TEST_ASSERT_FALSE(questcam::normalizeBaseUrl("", out, sizeof(out)));
  TEST_ASSERT_FALSE(questcam::normalizeBaseUrl("ftp://host/x", out, sizeof(out)));
  TEST_ASSERT_FALSE(questcam::normalizeBaseUrl("https://host/has space", out,
                                               sizeof(out)));
}

static void test_join_and_manifest_url() {
  char out[questcam::kUpdateUrlMax + 1];
  TEST_ASSERT_TRUE(questcam::manifestUrlFromBase("https://host/questcam", out,
                                                 sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("https://host/questcam/manifest.json", out);

  TEST_ASSERT_TRUE(questcam::joinUrl("https://host/questcam", "firmware.bin", out,
                                     sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("https://host/questcam/firmware.bin", out);

  TEST_ASSERT_TRUE(questcam::joinUrl("https://host/questcam", "/abs/firmware.bin",
                                     out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("https://host/abs/firmware.bin", out);

  TEST_ASSERT_TRUE(questcam::joinUrl(
      "https://host/questcam", "https://cdn.example/fw.bin", out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("https://cdn.example/fw.bin", out);
}

static void test_sha256_hex() {
  TEST_ASSERT_TRUE(questcam::isValidSha256Hex(
      "0123456789abcdef0123456789ABCDEF0123456789abcdef0123456789abcdef"));
  TEST_ASSERT_FALSE(questcam::isValidSha256Hex("abcd"));
  TEST_ASSERT_FALSE(questcam::isValidSha256Hex(
      "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdeg"));
}

static void test_parse_manifest_relative_url() {
  const char* json =
      "{"
      "\"build\":10600,"
      "\"version\":\"1.6\","
      "\"url\":\"firmware-1.6.bin\","
      "\"sha256\":\"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\","
      "\"size\":1234"
      "}";
  questcam::UpdateManifest manifest;
  TEST_ASSERT_TRUE(questcam::parseManifestJson(
      json, strlen(json), "https://host/questcam", manifest));
  TEST_ASSERT_EQUAL_UINT32(10600, manifest.build);
  TEST_ASSERT_EQUAL_UINT32(1234, manifest.size);
  TEST_ASSERT_EQUAL_STRING("1.6", manifest.version);
  TEST_ASSERT_EQUAL_STRING("https://host/questcam/firmware-1.6.bin",
                           manifest.url);
  TEST_ASSERT_EQUAL_STRING(
      "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef",
      manifest.sha256);
  TEST_ASSERT_TRUE(questcam::isNewerBuild(manifest.build, 10500));
  TEST_ASSERT_FALSE(questcam::isNewerBuild(manifest.build, 10600));
}

static void test_parse_manifest_rejects_bad() {
  questcam::UpdateManifest manifest;
  const char* missing =
      "{\"build\":1,\"version\":\"1\",\"url\":\"a.bin\",\"size\":1}";
  TEST_ASSERT_FALSE(questcam::parseManifestJson(
      missing, strlen(missing), "https://host/x", manifest));

  const char* badHash =
      "{\"build\":1,\"version\":\"1\",\"url\":\"a.bin\","
      "\"sha256\":\"zz\",\"size\":1}";
  TEST_ASSERT_FALSE(questcam::parseManifestJson(
      badHash, strlen(badHash), "https://host/x", manifest));
}

void runUpdateManifestTests() {
  RUN_TEST(test_normalize_base_url);
  RUN_TEST(test_join_and_manifest_url);
  RUN_TEST(test_sha256_hex);
  RUN_TEST(test_parse_manifest_relative_url);
  RUN_TEST(test_parse_manifest_rejects_bad);
}
