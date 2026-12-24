#include "net_select.h"

#include <string.h>

namespace questcam {
namespace {

void fillCandidate(const WifiProfile& profile, NetworkCandidate& out) {
  memset(&out, 0, sizeof(out));
  memcpy(out.ssid, profile.ssid, sizeof(out.ssid));
  memcpy(out.passphrase, profile.passphrase, sizeof(out.passphrase));
  out.priority = profile.priority;
  out.hidden = profile.hidden;
}

bool alreadyEmitted(const NetworkCandidate* out, size_t count,
                    const char* ssid) {
  for (size_t i = 0; i < count; ++i) {
    if (strcmp(out[i].ssid, ssid) == 0) {
      return true;
    }
  }
  return false;
}

}  // namespace

bool isNetworkVisible(const char* ssid, const VisibleNetwork* visible,
                      size_t visibleCount) {
  if (ssid == nullptr || visible == nullptr) {
    return false;
  }
  for (size_t i = 0; i < visibleCount; ++i) {
    if (strcmp(visible[i].ssid, ssid) == 0) {
      return true;
    }
  }
  return false;
}

size_t selectCandidates(const NetProfiles& profiles,
                        const VisibleNetwork* visible, size_t visibleCount,
                        NetworkCandidate* out, size_t maxOut) {
  if (out == nullptr || maxOut == 0) {
    return 0;
  }

  size_t emitted = 0;

  // 1. last_good wins when it is actually in range.
  const char* lastGood = profiles.lastGood();
  if (lastGood != nullptr && lastGood[0] != '\0') {
    const WifiProfile* preferred = profiles.find(lastGood);
    if (preferred != nullptr && !preferred->hidden &&
        isNetworkVisible(preferred->ssid, visible, visibleCount)) {
      fillCandidate(*preferred, out[emitted]);
      ++emitted;
    }
  }

  // 2. Remaining visible networks in user priority order.
  for (size_t i = 0; i < profiles.count() && emitted < maxOut; ++i) {
    const WifiProfile* profile = profiles.at(i);
    if (profile == nullptr || profile->hidden) {
      continue;
    }
    if (!isNetworkVisible(profile->ssid, visible, visibleCount)) {
      continue;
    }
    if (alreadyEmitted(out, emitted, profile->ssid)) {
      continue;
    }
    fillCandidate(*profile, out[emitted]);
    ++emitted;
  }

  // 3. Hidden profiles get one blind attempt, always last.
  for (size_t i = 0; i < profiles.count() && emitted < maxOut; ++i) {
    const WifiProfile* profile = profiles.at(i);
    if (profile == nullptr || !profile->hidden) {
      continue;
    }
    if (alreadyEmitted(out, emitted, profile->ssid)) {
      continue;
    }
    fillCandidate(*profile, out[emitted]);
    ++emitted;
  }

  return emitted;
}

}  // namespace questcam
