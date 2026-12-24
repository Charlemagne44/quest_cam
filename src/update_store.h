#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "update_manifest.h"

// NVS persistence for the optional OTA base URL. Empty string means OTA is off.

class UpdateStore {
 public:
  bool begin();

  // Copies the stored URL into `out` (empty when unset). Returns false only
  // when NVS is unavailable.
  bool loadUrl(char* out, size_t capacity);

  // Persists a normalized base URL, or clears the key when `url` is empty /
  // whitespace. Rejects values that fail normalizeBaseUrl (unless clearing).
  bool saveUrl(const char* url);

  bool ready() const { return ready_; }

 private:
  Preferences prefs_;
  bool ready_ = false;
};
