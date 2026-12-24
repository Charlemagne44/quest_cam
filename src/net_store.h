#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "net_profiles.h"

// NVS persistence for the Wi-Fi profile list. One blob keeps add/remove/reorder
// atomic and avoids a key per network.

class NetStore {
 public:
  bool begin();

  // Returns true when a stored list was read. An empty store is not an error:
  // `out` is cleared and true is returned.
  bool load(questcam::NetProfiles& out);

  // Serializes and persists. Returns false when NVS is unavailable or the blob
  // does not fit.
  bool save(const questcam::NetProfiles& profiles);

  bool ready() const { return ready_; }

 private:
  Preferences prefs_;
  bool ready_ = false;
};
