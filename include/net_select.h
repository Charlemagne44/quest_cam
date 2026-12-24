#pragma once

#include <stddef.h>
#include <stdint.h>

#include "net_profiles.h"

// Pure candidate ordering: scan results intersected with stored profiles.
// QuestNetworkManager owns the radios; this file only decides what to try and in
// which order, so the behaviour is testable on the host.

namespace questcam {

constexpr size_t kMaxVisibleNetworks = 24;
constexpr size_t kMaxCandidates = 3;

struct VisibleNetwork {
  char ssid[kSsidMaxBytes + 1];
  int16_t rssi;
  uint8_t authMode;
};

struct NetworkCandidate {
  char ssid[kSsidMaxBytes + 1];
  char passphrase[kPassphraseMaxBytes + 1];
  uint8_t priority;
  bool hidden;
};

// Order: last_good first when it is visible, then ascending priority, then
// hidden profiles (they never show up in a scan). Writes at most maxOut.
size_t selectCandidates(const NetProfiles& profiles,
                        const VisibleNetwork* visible, size_t visibleCount,
                        NetworkCandidate* out, size_t maxOut);

// True when `ssid` appears in the scan results.
bool isNetworkVisible(const char* ssid, const VisibleNetwork* visible,
                      size_t visibleCount);

}  // namespace questcam
