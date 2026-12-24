#include "device_api.h"

#include <SD.h>
#include <stdio.h>
#include <string.h>
#include <uri/UriBraces.h>

#include "config.h"
#include "device_api_logic.h"
#include "path_safety.h"
#include "quest_bank.h"

namespace {

constexpr size_t kQuestBodyMax = 64 * 1024;
constexpr size_t kSmallBodyMax = 1024;
constexpr size_t kCapturePageDefault = 24;
constexpr size_t kCapturePageMax = questcam::kIndexPageMax;

void copyString(char* destination, size_t capacity, const char* source) {
  if (destination == nullptr || capacity == 0) {
    return;
  }
  if (source == nullptr) {
    destination[0] = '\0';
    return;
  }
  size_t i = 0;
  while (source[i] != '\0' && i + 1 < capacity) {
    destination[i] = source[i];
    ++i;
  }
  destination[i] = '\0';
}

}  // namespace

void DeviceApi::begin(WebServer* server, QuestNetworkManager* net,
                      CaptureIndexStore* index, QuestStore* quests,
                      QuestClock* clock, CaptureService* capture, AppState* app,
                      StaticFiles* staticFiles, UpdateService* update) {
  server_ = server;
  net_ = net;
  index_ = index;
  quests_ = quests;
  clock_ = clock;
  capture_ = capture;
  app_ = app;
  staticFiles_ = staticFiles;
  update_ = update;

  uint8_t mac[6] = {0};
  WiFi.macAddress(mac);
  snprintf(deviceId_, sizeof(deviceId_), "qc-%02X%02X%02X", mac[3], mac[4],
           mac[5]);

  // The WebServer only exposes headers registered here; without this,
  // server.header("Accept-Encoding") is always empty and the pre-gzipped UI is
  // never served. Must run before begin().
  static const char* kCollectedHeaders[] = {"Accept-Encoding"};
  server_->collectHeaders(kCollectedHeaders, 1);

  server_->on("/api/status", HTTP_GET, [this]() {
    noteActivity();
    handleStatus();
  });
  server_->on("/api/captures", HTTP_GET, [this]() {
    noteActivity();
    handleCaptureList();
  });
  server_->on(UriBraces("/captures/{}"), HTTP_GET, [this]() {
    noteActivity();
    handleCaptureFile();
  });
  server_->on(UriBraces("/api/captures/{}"), HTTP_DELETE, [this]() {
    noteActivity();
    handleCaptureDelete();
  });
  server_->on("/api/time", HTTP_POST, [this]() {
    noteActivity();
    handleTime();
  });
  server_->on("/api/mode", HTTP_POST, [this]() {
    noteActivity();
    handleMode();
  });
  server_->on("/api/quests", HTTP_GET, [this]() {
    noteActivity();
    handleQuestsGet();
  });
  server_->on("/api/quests", HTTP_POST, [this]() {
    noteActivity();
    handleQuestsPost();
  });
  server_->on("/api/networks", HTTP_GET, [this]() {
    noteActivity();
    handleNetworksGet();
  });
  server_->on("/api/networks", HTTP_POST, [this]() {
    noteActivity();
    handleNetworkAdd();
  });
  server_->on("/api/networks", HTTP_DELETE, [this]() {
    noteActivity();
    handleNetworkDelete();
  });
  server_->on("/api/networks/reorder", HTTP_POST, [this]() {
    noteActivity();
    handleNetworkReorder();
  });
  server_->on("/api/networks/connect", HTTP_POST, [this]() {
    noteActivity();
    handleNetworkConnect();
  });
  server_->on("/api/networks/scan", HTTP_GET, [this]() {
    noteActivity();
    handleNetworkScan();
  });
  server_->on("/api/index/rebuild", HTTP_POST, [this]() {
    noteActivity();
    handleIndexRebuild();
  });
  server_->on("/api/config", HTTP_GET, [this]() {
    noteActivity();
    handleConfig();
  });
  server_->on("/api/update", HTTP_GET, [this]() {
    noteActivity();
    handleUpdateGet();
  });
  server_->on("/api/update", HTTP_POST, [this]() {
    noteActivity();
    handleUpdatePost();
  });
  server_->on("/api/update/check", HTTP_POST, [this]() {
    noteActivity();
    handleUpdateCheck();
  });
  server_->on("/api/update/apply", HTTP_POST, [this]() {
    noteActivity();
    handleUpdateApply();
  });

  // Captive-portal probes: send phones straight to the device page.
  const char* probes[] = {"/generate_204", "/hotspot-detect.html",
                          "/connecttest.txt", "/ncsi.txt"};
  for (const char* probe : probes) {
    server_->on(probe, HTTP_GET, [this]() {
      noteActivity();
      server_->sendHeader(F("Location"), F("http://192.168.4.1/"));
      server_->send(302, F("text/plain"), F(""));
    });
  }

  server_->onNotFound([this]() { staticFiles_->serve(*server_); });
  Serial.printf("DeviceApi: %s ready\n", deviceId_);
}

void DeviceApi::sendDoc(int code, JsonDocument& doc) {
  String body;
  serializeJson(doc, body);
  server_->sendHeader(F("Cache-Control"), F("no-store"));
  server_->send(code, F("application/json"), body);
}

void DeviceApi::sendError(int code, const char* message) {
  JsonDocument doc;
  doc["error"] = message;
  sendDoc(code, doc);
}

String DeviceApi::requestBody() const { return server_->arg("plain"); }

bool DeviceApi::readBody(JsonDocument& doc, size_t maxBytes) {
  const String body = requestBody();
  if (body.length() == 0 || body.length() > maxBytes) {
    return false;
  }
  if (deserializeJson(doc, body)) {
    return false;
  }
  return true;
}

void DeviceApi::handleStatus() {
  JsonDocument doc;
  doc["device_id"] = deviceId_;
  doc["fw"] = QC_FW_VERSION;
  doc["fw_build"] = QC_FW_BUILD;
  doc["hostname"] = QC_HOSTNAME;

  const NetworkStatus& status = net_->status();
  doc["mode"] = QuestNetworkManager::modeName(status.mode);
  doc["ssid"] = status.ssid;
  doc["ip"] = status.ip;
  doc["rssi"] = status.rssi;
  doc["ap_active"] = status.apActive;
  doc["failure"] = QuestNetworkManager::failureName(status.failure);
  doc["failure_ssid"] = status.failureSsid;

  char date[16];
  snprintf(date, sizeof(date), "%04u-%02u-%02u", clock_->year(),
           clock_->month(), clock_->day());
  char iso[32];
  clock_->nowIso(iso, sizeof(iso));

  doc["date"] = date;
  doc["time"] = iso;
  doc["time_source"] = clock_->timeSourceName();
  doc["tz"] = clock_->timeZone();
  doc["utc_offset"] = clock_->utcOffsetSeconds();
  // "mode" is already the network mode (online/ap/...), so this is separate.
  doc["capture_mode"] = AppState::modeName(app_->mode());

  // In free mode `quest` is today's prompt, kept so the page can offer a way
  // back; captures in free mode carry no quest tag.
  const Quest& quest = app_->todaysQuest();
  JsonObject questDoc = doc["quest"].to<JsonObject>();
  questDoc["id"] = quest.id != nullptr ? quest.id : "";
  questDoc["prompt"] = quest.prompt != nullptr ? quest.prompt : "";

  doc["captures"] = index_->count();
  doc["index_ready"] = index_->ready();
  doc["index_error"] = index_->lastError();

  JsonObject card = doc["card"].to<JsonObject>();
  const bool mounted = capture_->sdReady();
  card["mounted"] = mounted;
  card["total"] = mounted ? SD.totalBytes() : 0;
  card["used"] = mounted ? SD.usedBytes() : 0;

  doc["camera"] = capture_->cameraAvailable();
  doc["camera_state"] = capture_->cameraStateName();
  doc["rtc"] = clock_->hasRtc();
  if (idle_ != nullptr) {
    doc["idle_remaining_s"] = idle_->remainingMs(millis()) / 1000UL;
  }
  if (sleep_ != nullptr) {
    doc["wake_cause"] = sleep_->wakeCauseName();
  }
  doc["uptime"] = millis() / 1000UL;

  sendDoc(200, doc);
}

void DeviceApi::handleCaptureList() {
  const size_t limit = questcam::clampCaptureLimit(
      server_->arg("limit").toInt(), kCapturePageDefault, kCapturePageMax);
  const String before = server_->arg("before");

  static questcam::CapturePage page;
  const size_t count = index_->page(limit, before.c_str(), page);

  JsonDocument doc;
  JsonArray items = doc["items"].to<JsonArray>();
  for (size_t i = 0; i < count; ++i) {
    const questcam::CaptureIndexEntry& entry = page.items[i];
    JsonObject item = items.add<JsonObject>();
    item["id"] = entry.id;
    item["quest_id"] = entry.questId;
    item["prompt"] = entry.prompt;
    item["captured_at"] = entry.capturedAt;
    item["time_source"] = entry.timeSource;
    item["bytes"] = entry.bytes;
    char url[64];
    snprintf(url, sizeof(url), "/captures/%s.jpg", entry.id);
    item["url"] = url;
  }
  doc["next"] = page.next;
  doc["total"] = index_->count();
  sendDoc(200, doc);
}

void DeviceApi::handleCaptureFile() {
  const String argument = server_->pathArg(0);
  if (!argument.endsWith(".jpg")) {
    sendError(404, "not found");
    return;
  }
  char stem[questcam::kCaptureStemMaxBytes + 1] = {0};
  if (!questcam::parseCaptureArgument(argument.c_str(), stem, sizeof(stem))) {
    sendError(400, "bad capture id");
    return;
  }

  char path[80];
  snprintf(path, sizeof(path), "/captures/%s.jpg", stem);
  File file = SD.open(path, FILE_READ);
  if (!file) {
    sendError(404, "not found");
    return;
  }

  server_->sendHeader(F("Cache-Control"), F("public, max-age=31536000, immutable"));
  server_->streamFile(file, F("image/jpeg"));
  file.close();
}

void DeviceApi::handleCaptureDelete() {
  const String stem = server_->pathArg(0);
  if (!questcam::isValidCaptureStem(stem.c_str())) {
    sendError(400, "bad capture id");
    return;
  }

  char jpgPath[80];
  char metaPath[80];
  snprintf(jpgPath, sizeof(jpgPath), "/captures/%s.jpg", stem.c_str());
  snprintf(metaPath, sizeof(metaPath), "/captures/%s.json", stem.c_str());

  bool removedFiles = false;
  if (SD.exists(jpgPath)) {
    removedFiles = SD.remove(jpgPath) || removedFiles;
  }
  if (SD.exists(metaPath)) {
    removedFiles = SD.remove(metaPath) || removedFiles;
  }
  const bool removedIndex = index_->remove(stem.c_str());

  if (!removedFiles && !removedIndex) {
    sendError(404, "not found");
    return;
  }

  JsonDocument doc;
  doc["ok"] = true;
  doc["removed_files"] = removedFiles;
  doc["removed_index"] = removedIndex;
  sendDoc(200, doc);
}

void DeviceApi::handleTime() {
  JsonDocument in;
  if (!readBody(in, kSmallBodyMax)) {
    sendError(400, "invalid JSON body");
    return;
  }
  // `tz` (a POSIX rule) is optional. A body with only `tz` changes the zone and
  // leaves the clock alone; a body with neither is the old "bad epoch" error.
  // The zone goes first so the epoch below is turned into a local date with it.
  const char* tz = in["tz"].is<const char*>() ? in["tz"].as<const char*>()
                                              : nullptr;
  if (tz != nullptr && !clock_->setTimeZone(tz)) {
    sendError(400, "invalid time zone");
    return;
  }
  if (tz == nullptr || !in["epoch"].isNull()) {
    const uint32_t epoch = in["epoch"] | 0U;
    if (!clock_->setEpoch(epoch, TimeSource::Browser)) {
      sendError(400, "implausible epoch");
      return;
    }
  }
  app_->refreshQuest();

  char iso[32];
  clock_->nowIso(iso, sizeof(iso));
  JsonDocument doc;
  doc["ok"] = true;
  doc["time"] = iso;
  doc["epoch"] = clock_->nowEpoch();
  doc["source"] = clock_->timeSourceName();
  doc["tz"] = clock_->timeZone();
  sendDoc(200, doc);
}

void DeviceApi::handleMode() {
  JsonDocument in;
  if (!readBody(in, kSmallBodyMax)) {
    sendError(400, "invalid JSON body");
    return;
  }
  const char* mode = in["mode"] | "";
  if (strcmp(mode, "quest") == 0) {
    app_->setMode(CaptureMode::Quest);
  } else if (strcmp(mode, "free") == 0) {
    app_->setMode(CaptureMode::Free);
  } else {
    sendError(400, "mode must be \"quest\" or \"free\"");
    return;
  }

  JsonDocument doc;
  doc["ok"] = true;
  doc["mode"] = AppState::modeName(app_->mode());
  sendDoc(200, doc);
}

void DeviceApi::handleQuestsGet() {
  JsonDocument doc;
  JsonArray items = doc["items"].to<JsonArray>();
  for (size_t i = 0; i < quests_->count(); ++i) {
    const Quest& quest = quests_->questAt(i);
    JsonObject item = items.add<JsonObject>();
    item["id"] = quest.id;
    item["prompt"] = quest.prompt;
  }
  doc["count"] = quests_->count();
  sendDoc(200, doc);
}

void DeviceApi::handleQuestsPost() {
  const String body = requestBody();
  if (body.length() == 0 || body.length() > kQuestBodyMax) {
    sendError(413, "quest bank missing or too large");
    return;
  }

  char error[48] = {0};
  if (!questBankSave(quests_, body.c_str(), body.length(), error,
                     sizeof(error))) {
    sendError(400, error);
    return;
  }
  app_->refreshQuest();

  JsonDocument doc;
  doc["ok"] = true;
  doc["count"] = quests_->count();
  sendDoc(200, doc);
}

void DeviceApi::handleNetworksGet() {
  const questcam::NetProfiles& profiles = net_->profiles();
  const NetworkStatus& status = net_->status();

  JsonDocument doc;
  JsonArray nets = doc["nets"].to<JsonArray>();
  for (size_t i = 0; i < profiles.count(); ++i) {
    const questcam::WifiProfile* profile = profiles.at(i);
    JsonObject entry = nets.add<JsonObject>();
    entry["ssid"] = profile->ssid;
    entry["prio"] = profile->priority;
    entry["hidden"] = profile->hidden;
    entry["connected"] =
        status.mode == NetMode::Online &&
        strcmp(status.ssid, profile->ssid) == 0;
  }
  doc["mode"] = QuestNetworkManager::modeName(status.mode);
  doc["ssid"] = status.ssid;
  doc["ip"] = status.ip;
  doc["failure"] = QuestNetworkManager::failureName(status.failure);
  doc["failure_ssid"] = status.failureSsid;
  doc["ap_ssid"] = net_->apSsid();
  sendDoc(200, doc);
}

void DeviceApi::handleNetworkAdd() {
  JsonDocument in;
  if (!readBody(in, kSmallBodyMax)) {
    sendError(400, "invalid JSON body");
    return;
  }
  const char* ssid = in["ssid"] | "";
  const char* passphrase = in["pass"] | "";
  const bool hidden = in["hidden"] | false;
  if (ssid[0] == '\0') {
    sendError(400, "ssid required");
    return;
  }
  if (!net_->addProfile(ssid, passphrase, hidden)) {
    sendError(400, "profile rejected (bad length or list full)");
    return;
  }
  JsonDocument doc;
  doc["ok"] = true;
  doc["ssid"] = ssid;
  sendDoc(201, doc);
}

void DeviceApi::handleNetworkDelete() {
  const String ssid = server_->arg("ssid");
  if (ssid.length() == 0) {
    sendError(400, "ssid required");
    return;
  }
  if (!net_->removeProfile(ssid.c_str())) {
    sendError(404, "not found");
    return;
  }
  JsonDocument doc;
  doc["ok"] = true;
  sendDoc(200, doc);
}

void DeviceApi::handleNetworkReorder() {
  JsonDocument in;
  if (!readBody(in, kSmallBodyMax)) {
    sendError(400, "invalid JSON body");
    return;
  }
  JsonArray order = in["order"].as<JsonArray>();
  if (order.isNull()) {
    sendError(400, "order array required");
    return;
  }

  const char* ssids[questcam::kMaxWifiProfiles] = {0};
  size_t count = 0;
  for (JsonVariant value : order) {
    if (count >= questcam::kMaxWifiProfiles) {
      break;
    }
    const char* ssid = value | "";
    if (ssid[0] == '\0') {
      sendError(400, "empty ssid in order");
      return;
    }
    ssids[count++] = ssid;
  }

  if (!net_->reorderProfiles(ssids, count)) {
    sendError(400, "order must list every saved network exactly once");
    return;
  }
  JsonDocument doc;
  doc["ok"] = true;
  sendDoc(200, doc);
}

void DeviceApi::handleNetworkConnect() {
  JsonDocument in;
  if (!readBody(in, kSmallBodyMax)) {
    sendError(400, "invalid JSON body");
    return;
  }
  const char* ssid = in["ssid"] | "";
  if (ssid[0] == '\0') {
    sendError(400, "ssid required");
    return;
  }
  if (!net_->connectTo(ssid)) {
    sendError(404, "unknown network");
    return;
  }
  JsonDocument doc;
  doc["ok"] = true;
  doc["connecting"] = ssid;
  sendDoc(202, doc);
}

void DeviceApi::handleNetworkScan() {
  static questcam::VisibleNetwork visible[questcam::kMaxVisibleNetworks];
  const size_t found = net_->scanNow(visible, questcam::kMaxVisibleNetworks);

  JsonDocument doc;
  JsonArray nets = doc["nets"].to<JsonArray>();
  for (size_t i = 0; i < found; ++i) {
    JsonObject entry = nets.add<JsonObject>();
    entry["ssid"] = visible[i].ssid;
    entry["rssi"] = visible[i].rssi;
    entry["auth"] = questcam::authModeName(visible[i].authMode);
    entry["known"] = net_->profiles().find(visible[i].ssid) != nullptr;
  }
  doc["count"] = found;
  sendDoc(200, doc);
}

void DeviceApi::handleIndexRebuild() {
  const size_t count = index_->rebuild();
  JsonDocument doc;
  doc["ok"] = true;
  doc["count"] = count;
  sendDoc(200, doc);
}

void DeviceApi::handleConfig() {
  JsonDocument doc;
  doc["device_id"] = deviceId_;
  doc["hostname"] = QC_HOSTNAME;
  doc["fw"] = QC_FW_VERSION;
  doc["fw_build"] = QC_FW_BUILD;
  doc["ap_ssid"] = net_->apSsid();
  doc["profiles"] = net_->profiles().count();
  sendDoc(200, doc);
}

void DeviceApi::handleUpdateGet() {
  if (update_ == nullptr) {
    sendError(500, "update unavailable");
    return;
  }
  JsonDocument doc;
  doc["url"] = update_->url();
  doc["state"] = update_->stateName();
  doc["current_version"] = QC_FW_VERSION;
  doc["current_build"] = QC_FW_BUILD;
  doc["last_error"] = update_->lastError();
  if (update_->hasPending()) {
    JsonObject pending = doc["pending"].to<JsonObject>();
    pending["version"] = update_->pending().version;
    pending["build"] = update_->pending().build;
    pending["size"] = update_->pending().size;
  }
  sendDoc(200, doc);
}

void DeviceApi::handleUpdatePost() {
  if (update_ == nullptr) {
    sendError(500, "update unavailable");
    return;
  }
  JsonDocument body;
  if (!readBody(body, kSmallBodyMax)) {
    sendError(400, "invalid JSON body");
    return;
  }
  const char* url = body["url"] | "";
  if (!update_->setUrl(url)) {
    sendError(400, "invalid update URL");
    return;
  }
  JsonDocument doc;
  doc["ok"] = true;
  doc["url"] = update_->url();
  sendDoc(200, doc);
}

void DeviceApi::handleUpdateCheck() {
  if (update_ == nullptr) {
    sendError(500, "update unavailable");
    return;
  }
  if (update_->busy()) {
    sendError(409, "update in progress");
    return;
  }
  if (!net_->connected()) {
    sendError(409, "Wi-Fi not connected");
    return;
  }

  // Empty body keeps the saved source. A JSON `url` checks that host without
  // writing NVS, so Settings can probe a paste before Save.
  const String body = requestBody();
  if (body.length() > 0) {
    JsonDocument req;
    if (body.length() > kSmallBodyMax || deserializeJson(req, body)) {
      sendError(400, "invalid JSON body");
      return;
    }
    const char* url = req["url"] | "";
    if (url[0] != '\0') {
      char normalized[questcam::kUpdateUrlMax + 1];
      if (!questcam::normalizeBaseUrl(url, normalized, sizeof(normalized))) {
        sendError(400, "invalid update URL");
        return;
      }
      update_->checkUrl(normalized);
    } else {
      update_->checkNow();
    }
  } else {
    update_->checkNow();
  }

  JsonDocument doc;
  doc["ok"] = update_->state() != UpdateState::Error;
  doc["state"] = update_->stateName();
  doc["current_version"] = QC_FW_VERSION;
  doc["current_build"] = QC_FW_BUILD;
  doc["last_error"] = update_->lastError();
  if (update_->hasPending()) {
    JsonObject pending = doc["pending"].to<JsonObject>();
    pending["version"] = update_->pending().version;
    pending["build"] = update_->pending().build;
    pending["size"] = update_->pending().size;
  }
  // Always 200 so the UI can read state/last_error; `ok` marks success.
  sendDoc(200, doc);
}

void DeviceApi::handleUpdateApply() {
  if (update_ == nullptr) {
    sendError(500, "update unavailable");
    return;
  }
  if (!update_->hasPending()) {
    sendError(409, "no update available");
    return;
  }
  if (!net_->connected()) {
    sendError(409, "Wi-Fi not connected");
    return;
  }

  JsonDocument doc;
  doc["ok"] = true;
  doc["state"] = "applying";
  sendDoc(202, doc);
  // Flush the 202 before the blocking flash takes over the loop task.
  delay(100);
  update_->apply();
}
