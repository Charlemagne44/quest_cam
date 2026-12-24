#include "update_store.h"

#include <string.h>

namespace {

constexpr const char* kNamespace = "qc_upd";
constexpr const char* kUrlKey = "url";

}  // namespace

bool UpdateStore::begin() {
  ready_ = prefs_.begin(kNamespace, false);
  if (!ready_) {
    Serial.println(F("UpdateStore: NVS unavailable — update URL is volatile"));
  }
  return ready_;
}

bool UpdateStore::loadUrl(char* out, size_t capacity) {
  if (out == nullptr || capacity == 0) {
    return false;
  }
  out[0] = '\0';
  if (!ready_) {
    return false;
  }

  const String value = prefs_.getString(kUrlKey, "");
  if (value.length() + 1 > capacity) {
    Serial.println(F("UpdateStore: stored URL too long"));
    return false;
  }
  memcpy(out, value.c_str(), value.length() + 1);
  return true;
}

bool UpdateStore::saveUrl(const char* url) {
  if (!ready_) {
    return false;
  }

  const char* start = url != nullptr ? url : "";
  while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') {
    ++start;
  }
  if (*start == '\0') {
    prefs_.remove(kUrlKey);
    Serial.println(F("UpdateStore: update URL cleared"));
    return true;
  }

  char normalized[questcam::kUpdateUrlMax + 1];
  if (!questcam::normalizeBaseUrl(start, normalized, sizeof(normalized))) {
    Serial.println(F("UpdateStore: rejected update URL"));
    return false;
  }

  const size_t written = prefs_.putString(kUrlKey, normalized);
  if (written == 0) {
    Serial.println(F("UpdateStore: failed to persist update URL"));
    return false;
  }
  Serial.printf("UpdateStore: update URL set (%s)\n", normalized);
  return true;
}
