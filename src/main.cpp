#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <Wire.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app_state.h"
#include "button_gesture.h"
#include "capture_index_store.h"
#include "capture_service.h"
#include "clock.h"
#include "config.h"
#include "device_api.h"
#include "display_view.h"
#include "idle_timer.h"
#include "meta_writer.h"
#include "net_store.h"
#include "network_manager.h"
#include "path_safety.h"
#include "qr_payload.h"
#include "quest_bank.h"
#include "quest_store.h"
#include "quest_web_server.h"
#include "rtc_source.h"
#include "sleep_manager.h"
#include "static_files.h"
#include "time_sync_policy.h"
#include "update_service.h"
#include "update_store.h"

// HTTPS checks run on the Arduino loop task; give TLS extra stack headroom.
SET_LOOP_TASK_STACK_SIZE(24 * 1024);

// Shutter on D0 (GPIO1), INPUT_PULLUP — short to GND. Tap to capture, hold
// about 2 s to toggle free shoot, hold 5 s to enter deep sleep. Also acts as
// the EXT0 deep-sleep wake pin.
static constexpr int kShutterPin = D0;
static constexpr gpio_num_t kShutterWakeGpio = GPIO_NUM_1;

QuestStore gQuests;
DisplayView gDisplay;
Pcf8523Rtc gRtc;
SleepManager gSleep;
questcam::IdleTimer gIdle;
MetaWriter gMeta;
CaptureService gCapture;
AppState gApp;
QuestClock gClock;
NetStore gNetStore;
QuestNetworkManager gNet;
QuestWebServer gServer(80);
CaptureIndexStore gIndex;
StaticFiles gStatic;
UpdateStore gUpdateStore;
UpdateService gUpdate;
DeviceApi gApi;
questcam::BootTimeSyncPolicy gBootSync;
questcam::BootSyncState gLastBootSyncState = questcam::BootSyncState::Disabled;

NetMode gLastNetMode = NetMode::Boot;
NetMode gLastUpdateNetMode = NetMode::Boot;
char gLastNetIp[16] = {0};
// A normal boot that joins a saved network should leave the quest on screen
// instead of flashing the connection QR. Later transitions (and serial QR)
// still show it.
bool gSkipStartupOnlineQr = true;
bool gUpdateCheckPending = false;
uint32_t gUpdateCheckAtMs = 0;
constexpr uint32_t kUpdateCheckDelayMs = 750;
constexpr uint32_t kOnlineQrHoldMs = 10000;
constexpr uint32_t kApQrHoldMs = 15000;

questcam::ButtonGesture gShutter;
bool gLastShutterRaw = false;
bool gLongToggledMode = false;
bool gSleepRequested = false;
bool gForceSleepRequested = false;
bool gPendingCarriageReturn = false;
bool gPendingLineFeed = false;
String gSerialLine;

void noteActivity() { gIdle.noteActivity(millis()); }

[[noreturn]] void enterSleepMode(const char* reason) {
  Serial.printf("Sleep: entering deep sleep (%s) — press shutter to wake\n",
                reason);
  gDisplay.sleep();
  gServer.stop();
  gNet.shutdown();
  gCapture.shutdown();
  LittleFS.end();
  gClock.prepareForSleep();
  Wire.end();
  Serial.flush();
  gSleep.enterDeepSleep(kShutterWakeGpio);
}

bool startsWithIgnoreCase(const String& text, const char* prefix) {
  const size_t prefixLen = strlen(prefix);
  if (text.length() < prefixLen) {
    return false;
  }
  for (size_t i = 0; i < prefixLen; ++i) {
    const int a = tolower(static_cast<unsigned char>(text[i]));
    const int b = tolower(static_cast<unsigned char>(prefix[i]));
    if (a != b) {
      return false;
    }
  }
  return true;
}

// LittleFS holds the quest bank and the web UI, so it stays mounted for the
// whole session. The SD card is mounted separately by CaptureService.
bool mountLittleFs() {
  if (!LittleFS.begin(false)) {
    Serial.println(
        F("LittleFS: not mounted (run 'pio run -t uploadfs' to install "
          "/quests/quests.json and /www)"));
    return false;
  }
  return true;
}

void logBootCount() {
  Preferences prefs;
  if (!prefs.begin("qc_boot", false)) {
    return;
  }
  const uint32_t boots = prefs.getUInt("boots", 0) + 1;
  prefs.putUInt("boots", boots);
  prefs.end();
  Serial.printf("Boot #%lu\n", static_cast<unsigned long>(boots));
}

void applyClockToApp() { gApp.refreshQuest(); }

questcam::BootLinkState bootLinkState(const NetworkStatus& status) {
  switch (status.mode) {
    case NetMode::Online:
      return questcam::BootLinkState::Online;
    case NetMode::AccessPoint:
      return questcam::BootLinkState::Failed;
    case NetMode::Scanning:
    case NetMode::Connecting:
      return questcam::BootLinkState::Connecting;
    default:
      return questcam::BootLinkState::Offline;
  }
}

void noteBootSyncState(questcam::BootSyncState state) {
  if (state == gLastBootSyncState) {
    return;
  }
  gLastBootSyncState = state;
  Serial.printf("TimeSync: boot policy %s (%s)\n",
                questcam::BootTimeSyncPolicy::stateName(state),
                gClock.timeSourceName());
}

void printNetStatus() {
  const NetworkStatus& status = gNet.status();
  Serial.printf("net=%s ssid=%s ip=%s rssi=%d profiles=%u failure=%s\n",
                QuestNetworkManager::modeName(status.mode), status.ssid, status.ip,
                status.rssi, static_cast<unsigned>(gNet.profiles().count()),
                QuestNetworkManager::failureName(status.failure));
}

void handleTime() {
  char iso[32] = {0};
  gClock.nowIso(iso, sizeof(iso));
  Serial.printf("time=%s epoch=%lu source=%s real=%s tz=%s bootsync=%s\n", iso,
                static_cast<unsigned long>(gClock.nowEpoch()),
                gClock.timeSourceName(), gClock.hasRealTime() ? "yes" : "no",
                gClock.timeZone(),
                questcam::BootTimeSyncPolicy::stateName(gBootSync.state()));
}

void handleTimeZone(const String& line) {
  if (line.length() == 2) {
    Serial.printf("tz=%s offset=%ld s\n", gClock.timeZone(),
                  static_cast<long>(gClock.utcOffsetSeconds()));
    return;
  }
  if (line[2] != ' ' && line[2] != '\t') {
    Serial.println(F("Usage: TZ [posix-rule]  e.g. TZ EST5EDT,M3.2.0,M11.1.0"));
    return;
  }
  String rule = line.substring(3);
  rule.trim();
  if (!gClock.setTimeZone(rule.c_str())) {
    Serial.println(F("TZ: not a valid POSIX rule (e.g. EST5EDT,M3.2.0,M11.1.0)"));
    return;
  }
  applyClockToApp();
  Serial.printf("tz=%s offset=%ld s\n", gClock.timeZone(),
                static_cast<long>(gClock.utcOffsetSeconds()));
}

void handleNet(const String& line) {
  String rest = line.substring(3);
  rest.trim();
  printNetStatus();

  if (rest.length() == 0 || rest.equalsIgnoreCase("STATUS")) {
    return;
  }
  if (rest.equalsIgnoreCase("LIST")) {
    for (size_t i = 0; i < gNet.profiles().count(); ++i) {
      const questcam::WifiProfile* profile = gNet.profiles().at(i);
      Serial.printf("  %u: %s%s\n", static_cast<unsigned>(i), profile->ssid,
                    profile->hidden ? " (hidden)" : "");
    }
    return;
  }
  if (rest.equalsIgnoreCase("SCAN")) {
    questcam::VisibleNetwork visible[questcam::kMaxVisibleNetworks];
    const size_t found =
        gNet.scanNow(visible, questcam::kMaxVisibleNetworks);
    for (size_t i = 0; i < found; ++i) {
      Serial.printf("  %s (%d dBm, %s)\n", visible[i].ssid, visible[i].rssi,
                    questcam::authModeName(visible[i].authMode));
    }
    return;
  }
  if (rest.equalsIgnoreCase("RETRY")) {
    gNet.retryNow();
    return;
  }
  if (rest.equalsIgnoreCase("AP")) {
    const bool ok = gNet.forceAccessPoint();
    Serial.println(ok ? F("AP forced (saved profiles kept; NET RETRY to reconnect)")
                      : F("AP failed"));
    return;
  }
  if (rest.equalsIgnoreCase("CLEAR")) {
    gNet.forgetProfiles();
    gNet.retryNow();
    return;
  }
  if (startsWithIgnoreCase(rest, "ADD ")) {
    const String args = rest.substring(4);
    const int separator = args.indexOf('|');
    if (separator <= 0) {
      Serial.println(F("Usage: NET ADD ssid|pass"));
      return;
    }
    const String ssid = args.substring(0, separator);
    const String passphrase = args.substring(separator + 1);
    Serial.println(gNet.addProfile(ssid.c_str(), passphrase.c_str(), false)
                       ? F("Saved")
                       : F("Rejected"));
    return;
  }
  if (startsWithIgnoreCase(rest, "DEL ")) {
    const String ssid = rest.substring(4);
    Serial.println(gNet.removeProfile(ssid.c_str()) ? F("Removed")
                                                    : F("Not found"));
    return;
  }
  Serial.println(F("Unknown NET command (LIST/ADD/DEL/SCAN/RETRY/CLEAR/AP)"));
}

// Shows the current connection QR: online opens http://<ip>/; AP mode shows
// http://192.168.4.1/ with the AP name/password beside it.
bool showConnectionQr() {
  const NetworkStatus& status = gNet.status();
  char payload[questcam::kQrUrlPayloadMax + 1] = {0};
  if (status.mode == NetMode::Online) {
    if (!questcam::buildUrlPayload(status.ip, payload, sizeof(payload))) {
      return false;
    }
    return gApp.notifyQr(payload, nullptr, kOnlineQrHoldMs);
  }
  if (status.mode == NetMode::AccessPoint) {
    if (!questcam::buildApUrlPayload(payload, sizeof(payload))) {
      return false;
    }
    char caption[96];
    snprintf(caption, sizeof(caption), "SSID\n%s\nPass\n%s", gNet.apSsid(),
             gNet.apPassword());
    return gApp.notifyQr(payload, caption, kApQrHoldMs);
  }
  return false;
}

// Reflect network transitions on the OLED without fighting the quest loop.
void pollNetworkUi() {
  const NetworkStatus& status = gNet.status();
  if (status.mode == gLastNetMode && strcmp(status.ip, gLastNetIp) == 0) {
    return;
  }
  const bool hasNotice =
      status.mode == NetMode::Online || status.mode == NetMode::AccessPoint;
  if (hasNotice && gApp.phase() != AppPhase::Ready) {
    return;
  }
  gLastNetMode = status.mode;
  snprintf(gLastNetIp, sizeof(gLastNetIp), "%s", status.ip);

  if (status.mode == NetMode::Online) {
    if (gSkipStartupOnlineQr) {
      gSkipStartupOnlineQr = false;
      Serial.printf("QR: startup connection to %s, leaving quest visible\n",
                    status.ip);
    } else if (!showConnectionQr()) {
      gApp.notify("Wi-Fi connected", status.ip, 2500);
    }
  } else if (status.mode == NetMode::AccessPoint) {
    gSkipStartupOnlineQr = false;
    if (!showConnectionQr()) {
      gApp.notify(status.ssid, gNet.apPassword(), 6000);
    }
  }
}

void printHelp() {
  Serial.println(F("Commands:"));
  Serial.println(F("  DATE                show the current date"));
  Serial.println(F("  DATE YYYY-MM-DD     set + persist the date (local midnight)"));
  Serial.println(F("  TZ                  show the time zone rule"));
  Serial.println(F("  TZ <posix-rule>     set it, e.g. TZ EST5EDT,M3.2.0,M11.1.0"));
  Serial.println(F("  NEXT                advance one day"));
  Serial.println(F("  SHOT | CAPTURE      capture a JPEG + sidecar to microSD"));
  Serial.println(F("  FREE                toggle free shoot (same as holding the button)"));
  Serial.println(F("  STATUS              date, quest, phase, camera/SD, network"));
  Serial.println(F("  TIME                clock source and epoch"));
  Serial.println(F("  NET                 Wi-Fi status"));
  Serial.println(F("  NET LIST            saved networks"));
  Serial.println(F("  NET ADD ssid|pass   save (or update) a network"));
  Serial.println(F("  NET DEL ssid        forget a network"));
  Serial.println(F("  NET SCAN            scan and print nearby networks"));
  Serial.println(F("  NET RETRY           rescan and reconnect now"));
  Serial.println(F("  NET AP              force AP mode, keeping saved networks"));
  Serial.println(F("  NET CLEAR           forget every network"));
  Serial.println(F("  QR                  show the connection QR on the OLED"));
  Serial.println(F("  INDEX REBUILD       rebuild the capture index from sidecars"));
  Serial.println(F("  ORIENT              show sensor orientation (bit0 vflip, bit1 hmirror)"));
  Serial.println(F("  ORIENT 0-3          set it live (resets on reboot)"));
  Serial.println(F("  SLEEP               enter deep sleep now (shutter wakes)"));
  Serial.println(F("  SLEEP ON|OFF|<sec>  enable/disable auto-sleep or set timeout (5-86400s)"));
  Serial.println(F("  HELP                this list"));
}

void handleDate(const String& line) {
  if (line.length() == 4) {
    Serial.printf("Virtual date: %04u-%02u-%02u (doy %u)\n", gClock.year(),
                  gClock.month(), gClock.day(), gClock.dayOfYear());
    return;
  }
  if (line[4] != ' ' && line[4] != '\t') {
    Serial.println(F("Usage: DATE YYYY-MM-DD"));
    return;
  }

  int year = 0;
  int month = 0;
  int day = 0;
  char trailing = '\0';
  if (sscanf(line.c_str() + 5, "%d-%d-%d%c", &year, &month, &day, &trailing) !=
      3) {
    Serial.println(F("Usage: DATE YYYY-MM-DD"));
    return;
  }
  if (year < 2000 || year > 9999 || month < 1 || month > 12 || day < 1 ||
      day > 31) {
    Serial.println(F("DATE: components out of range"));
    return;
  }
  if (!gClock.setDate(static_cast<uint16_t>(year),
                      static_cast<uint8_t>(month),
                      static_cast<uint8_t>(day))) {
    Serial.println(F("DATE: not a real calendar date"));
    return;
  }

  applyClockToApp();
  Serial.printf("Date set: %04u-%02u-%02u (doy %u)\n", gClock.year(),
                gClock.month(), gClock.day(), gClock.dayOfYear());
}

void handleOrient(const String& line) {
  if (line.length() == 6) {
    const uint8_t mode = gCapture.orientation();
    Serial.printf("Orientation: %u (vflip=%u, hmirror=%u)\n",
                  static_cast<unsigned>(mode), static_cast<unsigned>(mode & 1),
                  static_cast<unsigned>((mode >> 1) & 1));
    Serial.println(F("Bit 0 = vflip, bit 1 = hmirror. Usage: ORIENT 0-3"));
    return;
  }
  int value = -1;
  char trailing = '\0';
  if ((line[6] != ' ' && line[6] != '\t') ||
      sscanf(line.c_str() + 7, "%d%c", &value, &trailing) != 1 || value < 0 ||
      value > 3) {
    Serial.println(F("Usage: ORIENT [0-3]  (bit 0 = vflip, bit 1 = hmirror)"));
    return;
  }
  const bool ok = gCapture.setOrientation(static_cast<uint8_t>(value));
  Serial.printf("ORIENT %d: %s\n", value, ok ? "applied" : "failed");
}

void handleSleep(const String& line) {
  if (line.length() == 5) {
    gSleepRequested = true;
    return;
  }
  String arg = line.substring(6);
  arg.trim();
  if (arg.equalsIgnoreCase("OFF")) {
    gIdle.setEnabled(false);
    Serial.println(F("Auto-sleep: OFF (resets to ON on reboot)"));
    return;
  }
  if (arg.equalsIgnoreCase("ON")) {
    gIdle.setEnabled(true);
    gIdle.noteActivity(millis());
    Serial.printf("Auto-sleep: ON (%lu s)\n",
                  static_cast<unsigned long>(gIdle.timeoutMs() / 1000UL));
    return;
  }
  long seconds = 0;
  char trailing = '\0';
  if (sscanf(arg.c_str(), "%ld%c", &seconds, &trailing) != 1 || seconds < 5 ||
      seconds > 86400) {
    Serial.println(F("Usage: SLEEP [ON|OFF|<seconds 5-86400>]"));
    return;
  }
  gIdle.setTimeoutMs(static_cast<uint32_t>(seconds) * 1000UL);
  gIdle.setEnabled(true);
  gIdle.noteActivity(millis());
  Serial.printf("Auto-sleep: ON (%ld s, resets to %lu s on reboot)\n", seconds,
                static_cast<unsigned long>(QC_IDLE_TIMEOUT_MS / 1000UL));
}

void handleSerialLine(const String& raw) {
  String line = raw;
  line.trim();
  if (line.length() == 0) {
    gApp.onShutter();
    return;
  }
  if (line.equalsIgnoreCase("SHOT") || line.equalsIgnoreCase("CAPTURE")) {
    gApp.onShutter();
    return;
  }
  if (line.equalsIgnoreCase("HELP")) {
    printHelp();
    return;
  }
  if (line.equalsIgnoreCase("FREE")) {
    gApp.toggleMode();
    Serial.printf("Mode: %s\n", AppState::modeName(gApp.mode()));
    return;
  }
  if (line.equalsIgnoreCase("NEXT")) {
    if (!gClock.advanceDay()) {
      Serial.println(F("NEXT: could not advance the date"));
      return;
    }
    applyClockToApp();
    Serial.printf("Advanced to %04u-%02u-%02u (doy %u)\n", gClock.year(),
                  gClock.month(), gClock.day(), gClock.dayOfYear());
    return;
  }
  if (line.equalsIgnoreCase("STATUS")) {
    const Quest& quest = gApp.todaysQuest();
    const NetworkStatus& net = gNet.status();
    Serial.printf(
        "date=%04u-%02u-%02u doy=%u phase=%d mode=%s quest=%s tz=%s camera=%s "
        "sd=%s orient=%u time=%s bootsync=%s rtc=%s wake=%s idle=%lus(%s) "
        "net=%s ssid=%s ip=%s\n",
        gClock.year(), gClock.month(), gClock.day(), gClock.dayOfYear(),
        static_cast<int>(gApp.phase()), AppState::modeName(gApp.mode()),
        quest.id ? quest.id : "?", gClock.timeZone(),
        gCapture.cameraStateName(), gCapture.sdReady() ? "OK" : "FAIL",
        static_cast<unsigned>(gCapture.orientation()), gClock.timeSourceName(),
        questcam::BootTimeSyncPolicy::stateName(gBootSync.state()),
        gClock.hasRtc() ? "OK" : "NONE", gSleep.wakeCauseName(),
        static_cast<unsigned long>(gIdle.remainingMs(millis()) / 1000UL),
        gIdle.enabled() ? "on" : "off", QuestNetworkManager::modeName(net.mode),
        net.ssid, net.ip);
    return;
  }
  if (startsWithIgnoreCase(line, "SLEEP") &&
      (line.length() == 5 || line[5] == ' ' || line[5] == '\t')) {
    handleSleep(line);
    return;
  }
  if (line.equalsIgnoreCase("TIME")) {
    handleTime();
    return;
  }
  if (startsWithIgnoreCase(line, "TZ") &&
      (line.length() == 2 || line[2] == ' ' || line[2] == '\t')) {
    handleTimeZone(line);
    return;
  }
  if (line.equalsIgnoreCase("QR")) {
    if (!showConnectionQr()) {
      const NetMode mode = gNet.status().mode;
      if (mode != NetMode::Online && mode != NetMode::AccessPoint) {
        Serial.printf("QR: no connection (net=%s)\n",
                      QuestNetworkManager::modeName(mode));
      } else {
        Serial.println(F("QR: unavailable right now"));
      }
    }
    return;
  }
  if (line.equalsIgnoreCase("INDEX REBUILD")) {
    const size_t count = gIndex.rebuild();
    Serial.printf("Index rebuilt: %u entries\n", static_cast<unsigned>(count));
    return;
  }
  if (startsWithIgnoreCase(line, "ORIENT") &&
      (line.length() == 6 || line[6] == ' ' || line[6] == '\t')) {
    handleOrient(line);
    return;
  }
  if (startsWithIgnoreCase(line, "NET")) {
    handleNet(line);
    return;
  }
  if (startsWithIgnoreCase(line, "DATE")) {
    handleDate(line);
    return;
  }
  Serial.printf("Unknown: %s (try HELP)\n", line.c_str());
}

void pollSerial() {
  while (Serial.available() > 0) {
    noteActivity();
    const char c = static_cast<char>(Serial.read());
    if (c == '\r') {
      if (gPendingLineFeed) {
        gPendingLineFeed = false;
        continue;
      }
      if (gSerialLine.length() > 0) {
        handleSerialLine(gSerialLine);
        gSerialLine = "";
      } else {
        gApp.onShutter();
      }
      // A following '\n' is part of the same CRLF newline, not a second Enter.
      gPendingCarriageReturn = true;
      continue;
    }
    if (c == '\n') {
      if (gPendingCarriageReturn) {
        gPendingCarriageReturn = false;
        continue;
      }
      if (gSerialLine.length() > 0) {
        handleSerialLine(gSerialLine);
        gSerialLine = "";
      } else {
        gApp.onShutter();
      }
      // Symmetric guard for terminals that send LFCR instead of CRLF.
      gPendingLineFeed = true;
      continue;
    }

    gPendingCarriageReturn = false;
    gPendingLineFeed = false;
    if (gSerialLine.length() < 64) {
      gSerialLine += c;
    }
  }
}

// Short press (on release) captures; holding ~2 s toggles free shoot; holding
// ~5 s enters deep sleep (reverting the 2 s toggle so mode stays intact).
void pollShutter() {
  const bool pressed = digitalRead(kShutterPin) == LOW;
  if (pressed != gLastShutterRaw) {
    gLastShutterRaw = pressed;
    noteActivity();
  }
  switch (gShutter.update(pressed, millis())) {
    case questcam::ButtonEvent::Short:
      noteActivity();
      gLongToggledMode = false;
      gApp.onShutter();
      break;
    case questcam::ButtonEvent::Long:
      noteActivity();
      gApp.toggleMode();
      gLongToggledMode = true;
      break;
    case questcam::ButtonEvent::VeryLong:
      noteActivity();
      if (gLongToggledMode) {
        gApp.toggleMode();
        gLongToggledMode = false;
      }
      gForceSleepRequested = true;
      break;
    case questcam::ButtonEvent::None:
      break;
  }
  if (!gShutter.held()) {
    gLongToggledMode = false;
  }
}

void setup() {
  gSleep.begin(kShutterWakeGpio);
  pinMode(kShutterPin, INPUT_PULLUP);
  gLastShutterRaw = digitalRead(kShutterPin) == LOW;
  gShutter.begin(gLastShutterRaw, millis());

  // USB CDC blocks each write for up to 2 s while a host is plugged in but not
  // reading (no monitor open), which stalled every log line in the main loop.
  // Never wait; the larger buffer keeps boot logs intact when a monitor is open.
  Serial.setTxBufferSize(4096);
  Serial.setTxTimeoutMs(0);
  Serial.begin(115200);
  if (!gSleep.wokeFromShutter()) {
    delay(500);
  }
  Serial.println();
  Serial.printf("Quest Camera — capture (wake=%s)\n", gSleep.wakeCauseName());

  if (!gQuests.begin()) {
    Serial.println(F("FATAL: empty quest bank"));
    return;
  }

  mountLittleFs();
  gDisplay.begin();
  gRtc.begin();
  gCapture.beginStorage(&gMeta);
  if (!gCapture.sdReady()) {
    Serial.println(F("Capture disabled: SD init failed — check Serial."));
  }

  const bool fromFile = questBankLoad(&gQuests);
  Serial.printf("Quests loaded: %u (%s)\n",
                static_cast<unsigned>(gQuests.count()),
                fromFile ? "SD/LittleFS" : "embedded");

  gIndex.begin();
  gClock.begin(&gRtc, gSleep.wokeFromDeepSleep());
  gApp.begin(&gQuests, &gDisplay, &gCapture, &gClock, &gIndex);
  gApp.refreshQuest();
  // Start AEC/AWB settle while the user reads the quest, so the first shutter
  // press after wake does not wait on camera warmup.
  gCapture.beginWarmup();
  // Finish AEC/AWB settle before the blocking Wi-Fi scan, while still polling
  // the shutter so a quick first press is not lost.
  while (gCapture.cameraWarming()) {
    pollSerial();
    pollShutter();
    gCapture.pumpWarmup();
    delay(2);
  }

  gNet.begin(&gNetStore);
  // Policy: if a saved network connects on boot, sync from NTP and let it
  // replace the restored RTC/virtual clock. No saved network => keep RTC.
  gBootSync.begin(gNet.profiles().count() > 0, millis());
  gLastBootSyncState = gBootSync.state();
  Serial.printf("TimeSync: boot policy %s\n",
                questcam::BootTimeSyncPolicy::stateName(gBootSync.state()));
  gUpdateStore.begin();
  gUpdate.begin(&gUpdateStore, &gApp, &gDisplay, noteActivity);
  gStatic.setActivityCallback(noteActivity);
  gApi.setActivityCallback(noteActivity);
  gApi.setSleepInfo(&gIdle, &gSleep);
  gApi.begin(&gServer, &gNet, &gIndex, &gQuests, &gClock, &gCapture, &gApp,
             &gStatic, &gUpdate);
  gServer.begin();
  Serial.printf("Web UI: http://%s.local/ or the IP above\n", QC_HOSTNAME);

  gIdle.begin(millis(), QC_IDLE_TIMEOUT_MS);
  logBootCount();

  Serial.printf("Ready (auto-sleep %lu s). HELP for commands.\n",
                static_cast<unsigned long>(gIdle.timeoutMs() / 1000UL));
}

void loop() {
  pollSerial();
  gCapture.pumpWarmup();
  pollShutter();

  gNet.tick();
  uint32_t epoch = 0;
  if (gNet.consumePendingEpoch(epoch)) {
    if (gClock.setEpoch(epoch, TimeSource::Ntp)) {
      gApp.refreshQuest();
      noteBootSyncState(gBootSync.markSynced());
    }
  }
  noteBootSyncState(gBootSync.update(bootLinkState(gNet.status()), millis()));
  if (gNet.ntpState() == NtpState::Failed) {
    noteBootSyncState(gBootSync.markNtpFailed());
  }
  // A browser time POST also satisfies the boot-time policy.
  if (gBootSync.active() && gClock.syncedThisBoot()) {
    noteBootSyncState(gBootSync.markSynced());
  }
  pollNetworkUi();

  // Serve HTTP before any blocking OTA work so the UI stays reachable.
  gServer.handleClient();

  // One OTA manifest check per STA association (not while in AP mode).
  // Delay slightly so the first browser requests can land after connect.
  const NetMode netMode = gNet.status().mode;
  if (netMode == NetMode::Online && gLastUpdateNetMode != NetMode::Online) {
    gUpdateCheckPending = true;
    gUpdateCheckAtMs = millis() + kUpdateCheckDelayMs;
  } else if (netMode != NetMode::Online) {
    gUpdateCheckPending = false;
  }
  gLastUpdateNetMode = netMode;
  if (gUpdateCheckPending && !gUpdate.busy() &&
      gApp.phase() == AppPhase::Ready &&
      static_cast<int32_t>(millis() - gUpdateCheckAtMs) >= 0) {
    gUpdateCheckPending = false;
    gUpdate.onStaOnline();
  }

  if (gClock.tick()) {
    applyClockToApp();
    Serial.printf("Clock: date advanced to %04u-%02u-%02u\n", gClock.year(),
                  gClock.month(), gClock.day());
  }

  gApp.tick();

  if (gForceSleepRequested && !gUpdate.busy()) {
    gForceSleepRequested = false;
    enterSleepMode("shutter hold");
  }

  const bool busy =
      gApp.busy() || gUpdate.busy() || gShutter.held();
  if (gSleepRequested && !busy) {
    gSleepRequested = false;
    enterSleepMode("serial");
  }
  if (gIdle.isExpired(millis(), busy)) {
    enterSleepMode("idle timeout");
  }

  delay(2);
}
