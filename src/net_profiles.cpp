#include "net_profiles.h"

#include <ArduinoJson.h>
#include <string.h>

namespace questcam {
namespace {

// Portable bounded copy: Linux CI has no strlcpy.
bool copyString(char* destination, size_t capacity, const char* source) {
  if (destination == nullptr || capacity == 0 || source == nullptr) {
    return false;
  }
  const size_t length = strlen(source);
  if (length >= capacity) {
    return false;
  }
  memcpy(destination, source, length + 1);
  return true;
}

bool isValidSsid(const char* ssid) {
  if (ssid == nullptr) {
    return false;
  }
  const size_t length = strlen(ssid);
  return length > 0 && length <= kSsidMaxBytes;
}

bool isValidPassphrase(const char* passphrase) {
  if (passphrase == nullptr) {
    return false;
  }
  return strlen(passphrase) <= kPassphraseMaxBytes;
}

}  // namespace

void NetProfiles::clear() {
  memset(items_, 0, sizeof(items_));
  count_ = 0;
  last_good_[0] = '\0';
}

const WifiProfile* NetProfiles::at(size_t index) const {
  if (index >= count_) {
    return nullptr;
  }
  return &items_[index];
}

const WifiProfile* NetProfiles::find(const char* ssid) const {
  if (ssid == nullptr) {
    return nullptr;
  }
  for (size_t i = 0; i < count_; ++i) {
    if (strcmp(items_[i].ssid, ssid) == 0) {
      return &items_[i];
    }
  }
  return nullptr;
}

bool NetProfiles::add(const char* ssid, const char* passphrase, bool hidden) {
  if (!isValidSsid(ssid) || !isValidPassphrase(passphrase)) {
    return false;
  }

  for (size_t i = 0; i < count_; ++i) {
    if (strcmp(items_[i].ssid, ssid) == 0) {
      if (!copyString(items_[i].passphrase, sizeof(items_[i].passphrase),
                      passphrase)) {
        return false;
      }
      items_[i].hidden = hidden;
      return true;
    }
  }

  if (count_ >= kMaxWifiProfiles) {
    return false;
  }

  WifiProfile& profile = items_[count_];
  memset(&profile, 0, sizeof(profile));
  if (!copyString(profile.ssid, sizeof(profile.ssid), ssid) ||
      !copyString(profile.passphrase, sizeof(profile.passphrase), passphrase)) {
    return false;
  }
  profile.priority = static_cast<uint8_t>(count_);
  profile.hidden = hidden;
  ++count_;
  return true;
}

bool NetProfiles::remove(const char* ssid) {
  if (ssid == nullptr) {
    return false;
  }
  for (size_t i = 0; i < count_; ++i) {
    if (strcmp(items_[i].ssid, ssid) != 0) {
      continue;
    }
    for (size_t j = i + 1; j < count_; ++j) {
      items_[j - 1] = items_[j];
    }
    --count_;
    memset(&items_[count_], 0, sizeof(items_[count_]));
    normalizePriorities();
    pruneLastGood();
    return true;
  }
  return false;
}

bool NetProfiles::reorder(const char* const* ssids, size_t count) {
  if (ssids == nullptr || count != count_) {
    return false;
  }

  WifiProfile reordered[kMaxWifiProfiles];
  bool used[kMaxWifiProfiles] = {false};

  for (size_t i = 0; i < count; ++i) {
    bool matched = false;
    for (size_t j = 0; j < count_; ++j) {
      if (used[j] || strcmp(items_[j].ssid, ssids[i]) != 0) {
        continue;
      }
      reordered[i] = items_[j];
      used[j] = true;
      matched = true;
      break;
    }
    if (!matched) {
      return false;
    }
  }

  for (size_t i = 0; i < count_; ++i) {
    items_[i] = reordered[i];
  }
  normalizePriorities();
  return true;
}

bool NetProfiles::setLastGood(const char* ssid) {
  if (find(ssid) == nullptr) {
    last_good_[0] = '\0';
    return false;
  }
  return copyString(last_good_, sizeof(last_good_), ssid);
}

void NetProfiles::clearLastGood() { last_good_[0] = '\0'; }

void NetProfiles::normalizePriorities() {
  for (size_t i = 0; i < count_; ++i) {
    items_[i].priority = static_cast<uint8_t>(i);
  }
}

void NetProfiles::pruneLastGood() {
  if (last_good_[0] != '\0' && find(last_good_) == nullptr) {
    last_good_[0] = '\0';
  }
}

void NetProfiles::sortByPriority() {
  for (size_t i = 1; i < count_; ++i) {
    const WifiProfile key = items_[i];
    size_t j = i;
    while (j > 0 && items_[j - 1].priority > key.priority) {
      items_[j] = items_[j - 1];
      --j;
    }
    items_[j] = key;
  }
}

size_t NetProfiles::toJson(char* buffer, size_t capacity) const {
  if (buffer == nullptr || capacity == 0) {
    return 0;
  }

  JsonDocument doc;
  doc["v"] = 1;
  if (last_good_[0] != '\0') {
    doc["last_good"] = last_good_;
  }
  JsonArray nets = doc["nets"].to<JsonArray>();
  for (size_t i = 0; i < count_; ++i) {
    JsonObject entry = nets.add<JsonObject>();
    entry["ssid"] = items_[i].ssid;
    entry["pass"] = items_[i].passphrase;
    entry["prio"] = items_[i].priority;
    entry["hidden"] = items_[i].hidden;
  }

  const size_t needed = measureJson(doc);
  if (needed + 1 > capacity) {
    return 0;
  }
  const size_t written = serializeJson(doc, buffer, capacity);
  return written == needed ? written : 0;
}

bool NetProfiles::fromJson(const char* json, size_t length) {
  if (json == nullptr || length == 0 || length > kProfilesJsonMax) {
    return false;
  }

  JsonDocument doc;
  if (deserializeJson(doc, json, length)) {
    return false;
  }

  NetProfiles parsed;
  JsonArray nets;
  if (doc.is<JsonArray>()) {
    nets = doc.as<JsonArray>();
  } else if (doc.is<JsonObject>()) {
    nets = doc["nets"].as<JsonArray>();
    const char* lastGood = doc["last_good"] | "";
    copyString(parsed.last_good_, sizeof(parsed.last_good_), lastGood);
  } else {
    return false;
  }
  if (nets.isNull()) {
    return false;
  }

  size_t index = 0;
  for (JsonObject item : nets) {
    const char* ssid = item["ssid"] | "";
    const char* pass = item["pass"] | "";
    const bool hidden = item["hidden"] | false;
    if (!parsed.add(ssid, pass, hidden)) {
      continue;  // invalid entry or list full: skip, keep the rest
    }
    const uint8_t priority = item["prio"] | static_cast<uint8_t>(index);
    parsed.items_[parsed.count_ - 1].priority = priority;
    ++index;
  }

  if (parsed.count_ == 0) {
    return false;
  }

  parsed.sortByPriority();
  parsed.normalizePriorities();
  parsed.pruneLastGood();
  *this = parsed;
  return true;
}

}  // namespace questcam
