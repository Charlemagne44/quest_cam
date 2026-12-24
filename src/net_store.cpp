#include "net_store.h"

namespace {

constexpr const char* kNamespace = "qc_net";
constexpr const char* kProfilesKey = "nets";

}  // namespace

bool NetStore::begin() {
  ready_ = prefs_.begin(kNamespace, false);
  if (!ready_) {
    Serial.println(F("NetStore: NVS unavailable — Wi-Fi profiles are volatile"));
  }
  return ready_;
}

bool NetStore::load(questcam::NetProfiles& out) {
  out.clear();
  if (!ready_) {
    return false;
  }

  const size_t length = prefs_.getBytesLength(kProfilesKey);
  if (length == 0) {
    Serial.println(F("NetStore: no Wi-Fi profiles stored"));
    return true;
  }
  if (length > questcam::kProfilesJsonMax) {
    Serial.printf("NetStore: stored blob too large (%u bytes)\n",
                  static_cast<unsigned>(length));
    return false;
  }

  char buffer[questcam::kProfilesJsonMax + 1];
  const size_t read = prefs_.getBytes(kProfilesKey, buffer, length);
  if (read != length) {
    Serial.println(F("NetStore: short read of profile blob"));
    return false;
  }
  buffer[length] = '\0';

  if (!out.fromJson(buffer, length)) {
    Serial.println(F("NetStore: stored profiles rejected — starting empty"));
    out.clear();
    return false;
  }

  Serial.printf("NetStore: loaded %u Wi-Fi profiles\n",
                static_cast<unsigned>(out.count()));
  return true;
}

bool NetStore::save(const questcam::NetProfiles& profiles) {
  if (!ready_) {
    return false;
  }

  char buffer[questcam::kProfilesJsonMax + 1];
  const size_t length = profiles.toJson(buffer, sizeof(buffer));
  if (length == 0) {
    Serial.println(F("NetStore: profile list does not fit the buffer"));
    return false;
  }

  const size_t written =
      prefs_.putBytes(kProfilesKey, buffer, length);
  if (written != length) {
    Serial.printf("NetStore: short write %u of %u\n",
                  static_cast<unsigned>(written),
                  static_cast<unsigned>(length));
    return false;
  }
  return true;
}
