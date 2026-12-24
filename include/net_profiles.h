#pragma once

#include <stddef.h>
#include <stdint.h>

// Wi-Fi profiles are pure data: parsing, ordering, and validation live here so
// they can be tested on the host. NVS I/O lives in src/net_store.*.

namespace questcam {

constexpr size_t kMaxWifiProfiles = 10;
constexpr size_t kSsidMaxBytes = 32;
constexpr size_t kPassphraseMaxBytes = 64;
constexpr size_t kProfilesJsonMax = 2048;

struct WifiProfile {
  char ssid[kSsidMaxBytes + 1];
  char passphrase[kPassphraseMaxBytes + 1];
  uint8_t priority;
  bool hidden;
};

class NetProfiles {
 public:
  void clear();

  size_t count() const { return count_; }
  const WifiProfile* at(size_t index) const;
  const WifiProfile* find(const char* ssid) const;

  // Adds or replaces (exact SSID match). Returns false for invalid input or a
  // full list. An empty passphrase means an open network.
  bool add(const char* ssid, const char* passphrase, bool hidden);

  bool remove(const char* ssid);

  // Reorders to match `ssids`. Fails without mutating when the set differs.
  bool reorder(const char* const* ssids, size_t count);

  bool setLastGood(const char* ssid);
  const char* lastGood() const { return last_good_; }
  void clearLastGood();

  // Serializes {"v":1,"last_good":...,"nets":[...]}. Returns bytes written
  // excluding the NUL, or 0 when the buffer is too small.
  size_t toJson(char* buffer, size_t capacity) const;

  // Parses the versioned object or a bare array (migration). Leaves the object
  // untouched and returns false on malformed input.
  bool fromJson(const char* json, size_t length);

 private:
  void sortByPriority();
  void normalizePriorities();
  void pruneLastGood();

  WifiProfile items_[kMaxWifiProfiles];
  size_t count_ = 0;
  char last_good_[kSsidMaxBytes + 1] = {0};
};

}  // namespace questcam
