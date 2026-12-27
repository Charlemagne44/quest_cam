#include <string.h>

#include <unity.h>

#include "qr_payload.h"
#include "qrcodegen.h"

static void test_url_payload() {
  char out[questcam::kQrUrlPayloadMax + 1];
  TEST_ASSERT_TRUE(
      questcam::buildUrlPayload("192.168.1.42", out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("http://192.168.1.42/", out);

  TEST_ASSERT_TRUE(
      questcam::buildUrlPayload("255.255.255.255", out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("http://255.255.255.255/", out);

  TEST_ASSERT_TRUE(questcam::buildApUrlPayload(out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("http://192.168.4.1/", out);
}

static void test_url_payload_rejects_bad_ip() {
  char out[questcam::kQrUrlPayloadMax + 1];
  TEST_ASSERT_FALSE(questcam::buildUrlPayload(nullptr, out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING("", out);
  TEST_ASSERT_FALSE(questcam::buildUrlPayload("", out, sizeof(out)));
  TEST_ASSERT_FALSE(questcam::buildUrlPayload("192.168.1", out, sizeof(out)));
  TEST_ASSERT_FALSE(
      questcam::buildUrlPayload("192.168.1.256", out, sizeof(out)));
  TEST_ASSERT_FALSE(
      questcam::buildUrlPayload("192.168.1.1.2", out, sizeof(out)));
  TEST_ASSERT_FALSE(
      questcam::buildUrlPayload("192.168.1.a", out, sizeof(out)));
  TEST_ASSERT_FALSE(
      questcam::buildUrlPayload("192.168.1.42/", out, sizeof(out)));
  TEST_ASSERT_FALSE(
      questcam::buildUrlPayload(" 192.168.1.42", out, sizeof(out)));
}

static void test_url_payload_capacity() {
  char exact[] = "http://1.2.3.4/";
  char out[sizeof(exact)];
  TEST_ASSERT_TRUE(questcam::buildUrlPayload("1.2.3.4", out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING(exact, out);

  char tooSmall[sizeof(exact) - 1];
  tooSmall[0] = 'x';
  TEST_ASSERT_FALSE(questcam::buildUrlPayload("1.2.3.4", tooSmall,
                                               sizeof(tooSmall)));
  TEST_ASSERT_EQUAL_STRING("", tooSmall);
  TEST_ASSERT_FALSE(questcam::buildUrlPayload("1.2.3.4", nullptr, 0));
}

static void test_wifi_join_payload() {
  char out[questcam::kQrWifiPayloadMax + 1];
  TEST_ASSERT_TRUE(questcam::buildWifiJoinPayload(
      "QuestCam-AB12", "questcamAB12", out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING(
      "WIFI:T:WPA;S:QuestCam-AB12;P:questcamAB12;;", out);
}

static void test_wifi_join_escapes_special_characters() {
  char out[questcam::kQrWifiPayloadMax + 1];
  TEST_ASSERT_TRUE(questcam::buildWifiJoinPayload(
      "A;B,C:D\"E\\F", "p;w,d\"e\\:f", out, sizeof(out)));
  TEST_ASSERT_EQUAL_STRING(
      "WIFI:T:WPA;S:A\\;B\\,C\\:D\\\"E\\\\F;P:p\\;w\\,d\\\"e\\\\\\:f;;",
      out);
}

static void test_wifi_join_rejects_bad_input() {
  char out[questcam::kQrWifiPayloadMax + 1];
  TEST_ASSERT_FALSE(
      questcam::buildWifiJoinPayload(nullptr, "pass", out, sizeof(out)));
  TEST_ASSERT_FALSE(
      questcam::buildWifiJoinPayload("", "pass", out, sizeof(out)));
  TEST_ASSERT_FALSE(
      questcam::buildWifiJoinPayload("ssid", nullptr, out, sizeof(out)));

  char small[12];
  TEST_ASSERT_FALSE(
      questcam::buildWifiJoinPayload("ssid", "pass", small, sizeof(small)));
  TEST_ASSERT_EQUAL_STRING("", small);
}

static bool encodesAtVersion(const char* payload, qrcodegen_Ecc ecc,
                             int maxVersion, int expectedSize) {
  uint8_t temp[qrcodegen_BUFFER_LEN_FOR_VERSION(4)];
  uint8_t code[qrcodegen_BUFFER_LEN_FOR_VERSION(4)];
  if (!qrcodegen_encodeText(payload, temp, code, ecc, 1, maxVersion,
                            qrcodegen_Mask_AUTO, true)) {
    return false;
  }
  return qrcodegen_getSize(code) == expectedSize;
}

static void test_url_payload_fits_oled_qr() {
  char out[questcam::kQrUrlPayloadMax + 1];
  TEST_ASSERT_TRUE(
      questcam::buildUrlPayload("192.168.100.100", out, sizeof(out)));
  // Version 2 = 25x25 modules, which renders at 2x on the 128x64 OLED.
  TEST_ASSERT_TRUE(encodesAtVersion(out, qrcodegen_Ecc_MEDIUM, 2, 25));

  TEST_ASSERT_TRUE(questcam::buildApUrlPayload(out, sizeof(out)));
  TEST_ASSERT_TRUE(encodesAtVersion(out, qrcodegen_Ecc_MEDIUM, 2, 25));
}

static void test_wifi_join_payload_needs_larger_qr() {
  char out[questcam::kQrWifiPayloadMax + 1];
  TEST_ASSERT_TRUE(questcam::buildWifiJoinPayload(
      "QuestCam-AB12", "questcamAB12", out, sizeof(out)));
  // ~43 bytes exceeds version 2 at medium ECC; that is why the AP screen shows
  // the short URL QR plus credentials rather than a Wi-Fi join QR.
  TEST_ASSERT_FALSE(encodesAtVersion(out, qrcodegen_Ecc_MEDIUM, 2, 25));
  TEST_ASSERT_TRUE(encodesAtVersion(out, qrcodegen_Ecc_LOW, 3, 29));
}

void runQrTests() {
  RUN_TEST(test_url_payload);
  RUN_TEST(test_url_payload_rejects_bad_ip);
  RUN_TEST(test_url_payload_capacity);
  RUN_TEST(test_wifi_join_payload);
  RUN_TEST(test_wifi_join_escapes_special_characters);
  RUN_TEST(test_wifi_join_rejects_bad_input);
  RUN_TEST(test_url_payload_fits_oled_qr);
  RUN_TEST(test_wifi_join_payload_needs_larger_qr);
}
