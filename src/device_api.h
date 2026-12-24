#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <WebServer.h>
#include <stddef.h>

#include "app_state.h"
#include "capture_index_store.h"
#include "capture_service.h"
#include "clock.h"
#include "idle_timer.h"
#include "network_manager.h"
#include "quest_store.h"
#include "sleep_manager.h"
#include "static_files.h"
#include "update_service.h"

// JSON API for the onboard web UI. Every route is same-origin with the page,
// so there is no CORS handling here. Read routes are open; the mutating routes
// assume the device is on a trusted LAN or its own WPA2 access point.

class DeviceApi {
 public:
  using ActivityCallback = void (*)();

  void begin(WebServer* server, QuestNetworkManager* net, CaptureIndexStore* index,
             QuestStore* quests, QuestClock* clock, CaptureService* capture,
             AppState* app, StaticFiles* staticFiles, UpdateService* update);

  void setActivityCallback(ActivityCallback cb) { onActivity_ = cb; }
  void setSleepInfo(const questcam::IdleTimer* idle, const SleepManager* sleep) {
    idle_ = idle;
    sleep_ = sleep;
  }

 private:
  void handleStatus();
  void handleCaptureList();
  void handleCaptureFile();
  void handleCaptureDelete();
  void handleTime();
  void handleMode();
  void handleQuestsGet();
  void handleQuestsPost();
  void handleNetworksGet();
  void handleNetworkAdd();
  void handleNetworkDelete();
  void handleNetworkReorder();
  void handleNetworkConnect();
  void handleNetworkScan();
  void handleIndexRebuild();
  void handleConfig();
  void handleUpdateGet();
  void handleUpdatePost();
  void handleUpdateCheck();
  void handleUpdateApply();

  void sendDoc(int code, JsonDocument& doc);
  void sendError(int code, const char* message);
  bool readBody(JsonDocument& doc, size_t maxBytes);
  String requestBody() const;
  void noteActivity() const {
    if (onActivity_ != nullptr) {
      onActivity_();
    }
  }

  WebServer* server_ = nullptr;
  QuestNetworkManager* net_ = nullptr;
  CaptureIndexStore* index_ = nullptr;
  QuestStore* quests_ = nullptr;
  QuestClock* clock_ = nullptr;
  CaptureService* capture_ = nullptr;
  AppState* app_ = nullptr;
  StaticFiles* staticFiles_ = nullptr;
  UpdateService* update_ = nullptr;
  const questcam::IdleTimer* idle_ = nullptr;
  const SleepManager* sleep_ = nullptr;
  ActivityCallback onActivity_ = nullptr;
  char deviceId_[16] = {0};
};
