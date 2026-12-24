// Stage 2.5 bring-up: Wi-Fi only.
//
// Scans, joins the network from secrets.h (or QC_WIFI_SSID/-PASS build flags),
// prints the IP and RSSI, then checks NTP. Nothing else runs here on purpose:
// if this fails, the problem is the radio or the credentials, not the app.

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>

#include <time.h>

#include "config.h"

#if __has_include("secrets.h")
#include "secrets.h"
#endif

#ifndef QC_WIFI_SSID
#define QC_WIFI_SSID ""
#endif
#ifndef QC_WIFI_PASS
#define QC_WIFI_PASS ""
#endif

namespace {

constexpr uint32_t kConnectTimeoutMs = 15000;
constexpr uint32_t kNtpTimeoutMs = 10000;

uint32_t gConnectStartedMs = 0;
uint32_t gNtpStartedMs = 0;
bool gConnecting = false;
bool gConnected = false;
bool gNtpDone = false;

void scanNetworks() {
  Serial.println(F("Scanning..."));
  const int16_t found = WiFi.scanNetworks(false, true);
  if (found <= 0) {
    Serial.printf("Scan found %d networks\n", found);
    return;
  }
  for (int16_t i = 0; i < found; ++i) {
    Serial.printf("  %2d dBm  %-32s  ch %2d  auth %d\n", WiFi.RSSI(i),
                  WiFi.SSID(i).c_str(), WiFi.channel(i),
                  static_cast<int>(WiFi.encryptionType(i)));
  }
  WiFi.scanDelete();
}

void reportStatus() {
  const wl_status_t status = WiFi.status();
  Serial.printf("status=%d ip=%s rssi=%d\n", static_cast<int>(status),
                WiFi.localIP().toString().c_str(), WiFi.RSSI());
}

void checkNtp() {
  const time_t now = time(nullptr);
  if (now > 1600000000) {
    struct tm utc = {};
    gmtime_r(&now, &utc);
    char stamp[32];
    strftime(stamp, sizeof(stamp), "%Y-%m-%dT%H:%M:%SZ", &utc);
    Serial.printf("NTP OK: %s (%lu)\n", stamp,
                  static_cast<unsigned long>(now));
    gNtpDone = true;
    return;
  }
  if (millis() - gNtpStartedMs > kNtpTimeoutMs) {
    Serial.println(F("NTP: no answer (UDP 123 may be filtered)"));
    gNtpDone = true;
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println(F("Quest Camera — Wi-Fi bring-up"));

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  esp_wifi_set_country_code(QC_WIFI_COUNTRY, true);

  scanNetworks();

  const char* ssid = QC_WIFI_SSID;
  const char* pass = QC_WIFI_PASS;
  if (ssid[0] == '\0') {
    Serial.println(
        F("No credentials: copy include/secrets.example.h to include/secrets.h"));
    return;
  }

  Serial.printf("Connecting to %s...\n", ssid);
  WiFi.begin(ssid, pass);
  gConnecting = true;
  gConnectStartedMs = millis();
}

void loop() {
  if (gConnecting) {
    if (WiFi.status() == WL_CONNECTED) {
      gConnecting = false;
      gConnected = true;
      Serial.println(F("Connected."));
      reportStatus();
      Serial.printf("mDNS host: %s.local\n", QC_HOSTNAME);
      configTime(0, 0, "pool.ntp.org", "time.google.com");
      gNtpStartedMs = millis();
      return;
    }
    if (millis() - gConnectStartedMs > kConnectTimeoutMs) {
      gConnecting = false;
      Serial.printf("Timed out, status=%d\n", static_cast<int>(WiFi.status()));
    }
    delay(50);
    return;
  }

  if (gConnected && !gNtpDone) {
    checkNtp();
    delay(100);
    return;
  }

  delay(1000);
}
