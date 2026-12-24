#include "path_safety.h"

#include <string.h>

namespace questcam {
namespace {

bool isAllowedByte(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-' ||
         c == '/';
}

bool equalsIgnoreCase(const char* a, const char* b) {
  while (*a != '\0' && *b != '\0') {
    char ca = *a;
    char cb = *b;
    if (ca >= 'A' && ca <= 'Z') {
      ca = static_cast<char>(ca - 'A' + 'a');
    }
    if (cb >= 'A' && cb <= 'Z') {
      cb = static_cast<char>(cb - 'A' + 'a');
    }
    if (ca != cb) {
      return false;
    }
    ++a;
    ++b;
  }
  return *a == '\0' && *b == '\0';
}

}  // namespace

bool sanitizeStaticPath(const char* uri, char* out, size_t capacity) {
  if (uri == nullptr || out == nullptr || capacity < 2) {
    return false;
  }

  const size_t length = strlen(uri);
  if (length == 0 || length > kMaxStaticPathBytes || uri[0] != '/') {
    return false;
  }
  for (size_t i = 0; i < length; ++i) {
    if (!isAllowedByte(uri[i])) {
      return false;
    }
  }
  if (strstr(uri, "..") != nullptr) {
    return false;
  }

  // Collapse repeated slashes.
  char collapsed[kMaxStaticPathBytes + 1];
  size_t written = 0;
  for (size_t i = 0; i < length; ++i) {
    if (uri[i] == '/' && written > 0 && collapsed[written - 1] == '/') {
      continue;
    }
    collapsed[written++] = uri[i];
  }
  collapsed[written] = '\0';

  const bool needsIndex =
      written == 1 || collapsed[written - 1] == '/';
  if (needsIndex) {
    static const char kIndex[] = "index.html";
    const size_t prefix = written == 1 ? 1 : written;  // keep the single "/"
    const size_t needed = prefix + sizeof(kIndex) - 1 + 1;
    if (needed > capacity) {
      return false;
    }
    memcpy(out, collapsed, prefix);
    memcpy(out + prefix, kIndex, sizeof(kIndex) - 1);
    out[prefix + sizeof(kIndex) - 1] = '\0';
    return true;
  }

  if (written + 1 > capacity) {
    return false;
  }
  memcpy(out, collapsed, written + 1);
  return true;
}

const char* contentTypeForPath(const char* path) {
  if (path == nullptr) {
    return "application/octet-stream";
  }
  const char* extension = strrchr(path, '.');
  if (extension == nullptr) {
    return "application/octet-stream";
  }

  if (equalsIgnoreCase(extension, ".html") ||
      equalsIgnoreCase(extension, ".htm")) {
    return "text/html";
  }
  if (equalsIgnoreCase(extension, ".js")) {
    return "text/javascript";
  }
  if (equalsIgnoreCase(extension, ".css")) {
    return "text/css";
  }
  if (equalsIgnoreCase(extension, ".json") ||
      equalsIgnoreCase(extension, ".map")) {
    return "application/json";
  }
  if (equalsIgnoreCase(extension, ".svg")) {
    return "image/svg+xml";
  }
  if (equalsIgnoreCase(extension, ".png")) {
    return "image/png";
  }
  if (equalsIgnoreCase(extension, ".jpg") ||
      equalsIgnoreCase(extension, ".jpeg")) {
    return "image/jpeg";
  }
  if (equalsIgnoreCase(extension, ".ico")) {
    return "image/x-icon";
  }
  if (equalsIgnoreCase(extension, ".txt")) {
    return "text/plain";
  }
  if (equalsIgnoreCase(extension, ".webmanifest")) {
    return "application/manifest+json";
  }
  if (equalsIgnoreCase(extension, ".gz")) {
    // Matches the WebServer mime table, so a direct .gz download is not also
    // marked Content-Encoding: gzip by streamFile().
    return "application/x-gzip";
  }
  return "application/octet-stream";
}

const char* authModeName(unsigned int authMode) {
  switch (authMode) {
    case 0:
      return "open";
    case 1:
      return "wep";
    case 2:
      return "wpa";
    case 3:
      return "wpa2";
    case 4:
      return "wpa2-enterprise";
    case 5:
      return "wpa3";
    case 6:
      return "wpa3-enterprise";
    default:
      return "wpa2-wpa3";
  }
}

}  // namespace questcam
