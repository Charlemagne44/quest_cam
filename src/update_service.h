#pragma once

#include <Arduino.h>
#include <stdint.h>

#include "app_state.h"
#include "display_view.h"
#include "update_manifest.h"
#include "update_store.h"

enum class UpdateState : uint8_t {
  Idle,
  Checking,
  Available,
  Applying,
  Error,
};

// Fetches a self-hosted manifest, surfaces Available for UI confirm, then
// streams the firmware.bin into the inactive OTA partition after apply().

class UpdateService {
 public:
  void begin(UpdateStore* store, AppState* app, DisplayView* display,
             void (*noteActivity)());

  UpdateState state() const { return state_; }
  const char* stateName() const;
  const char* lastError() const { return lastError_; }
  const char* url() const { return url_; }
  bool hasPending() const { return state_ == UpdateState::Available; }
  const questcam::UpdateManifest& pending() const { return pending_; }
  bool busy() const {
    return state_ == UpdateState::Checking || state_ == UpdateState::Applying;
  }

  // One-shot after STA becomes Online. No-op when URL empty or already busy.
  void onStaOnline();

  // Manual / auto check. Returns false when offline, URL empty, or busy.
  // checkNow() uses the saved source. checkUrl() fetches `url` without saving.
  bool checkNow();
  bool checkUrl(const char* url);

  // Download + flash only from Available. Reboots on success (does not return).
  bool apply();

  bool setUrl(const char* url);
  void reloadUrl();

 private:
  void setError(const char* message);
  void setState(UpdateState state);
  bool fetchText(const char* url, String& body, int& httpCode);
  bool checkFromBase(const char* baseUrl);
  bool downloadAndFlash(const questcam::UpdateManifest& manifest);

  UpdateStore* store_ = nullptr;
  AppState* app_ = nullptr;
  DisplayView* display_ = nullptr;
  void (*noteActivity_)() = nullptr;

  bool skipAutoCheck_ = false;
  UpdateState state_ = UpdateState::Idle;
  char url_[questcam::kUpdateUrlMax + 1] = {0};
  char lastError_[96] = {0};
  questcam::UpdateManifest pending_{};
};
