#include "update_manifest.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include <ArduinoJson.h>

namespace questcam {
namespace {

void copyBounded(char* destination, size_t capacity, const char* source) {
  if (destination == nullptr || capacity == 0) {
    return;
  }
  if (source == nullptr) {
    destination[0] = '\0';
    return;
  }
  size_t i = 0;
  while (source[i] != '\0' && i + 1 < capacity) {
    destination[i] = source[i];
    ++i;
  }
  destination[i] = '\0';
}

const char* skipSpaces(const char* text) {
  while (text != nullptr && (*text == ' ' || *text == '\t' || *text == '\r' ||
                             *text == '\n')) {
    ++text;
  }
  return text;
}

bool hasSpace(const char* text) {
  if (text == nullptr) {
    return true;
  }
  for (const char* p = text; *p != '\0'; ++p) {
    if (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
      return true;
    }
  }
  return false;
}

bool startsWith(const char* text, const char* prefix) {
  if (text == nullptr || prefix == nullptr) {
    return false;
  }
  while (*prefix != '\0') {
    if (*text != *prefix) {
      return false;
    }
    ++text;
    ++prefix;
  }
  return true;
}

bool isAbsoluteHttpUrl(const char* text) {
  return startsWith(text, "http://") || startsWith(text, "https://");
}

// Scheme + authority end: first '/' after "://", or end of string.
const char* pathStart(const char* absoluteUrl) {
  const char* scheme = strstr(absoluteUrl, "://");
  if (scheme == nullptr) {
    return nullptr;
  }
  const char* authority = scheme + 3;
  const char* slash = strchr(authority, '/');
  return slash != nullptr ? slash : absoluteUrl + strlen(absoluteUrl);
}

}  // namespace

bool normalizeBaseUrl(const char* in, char* out, size_t capacity) {
  if (out == nullptr || capacity == 0) {
    return false;
  }
  out[0] = '\0';
  const char* start = skipSpaces(in);
  if (start == nullptr || *start == '\0') {
    return false;
  }

  size_t length = strlen(start);
  while (length > 0 && (start[length - 1] == ' ' || start[length - 1] == '\t' ||
                        start[length - 1] == '\r' || start[length - 1] == '\n')) {
    --length;
  }
  while (length > 1 && start[length - 1] == '/') {
    --length;
  }
  if (length == 0 || length + 1 > capacity || length > kUpdateUrlMax) {
    return false;
  }

  char buffer[kUpdateUrlMax + 1];
  memcpy(buffer, start, length);
  buffer[length] = '\0';
  if (hasSpace(buffer) || !isAbsoluteHttpUrl(buffer)) {
    return false;
  }

  copyBounded(out, capacity, buffer);
  return true;
}

bool joinUrl(const char* base, const char* relative, char* out, size_t capacity) {
  if (out == nullptr || capacity == 0 || base == nullptr || relative == nullptr) {
    return false;
  }
  out[0] = '\0';

  if (relative[0] == '\0') {
    return false;
  }
  if (isAbsoluteHttpUrl(relative)) {
    if (strlen(relative) + 1 > capacity || hasSpace(relative)) {
      return false;
    }
    copyBounded(out, capacity, relative);
    return true;
  }

  char normalized[kUpdateUrlMax + 1];
  if (!normalizeBaseUrl(base, normalized, sizeof(normalized))) {
    return false;
  }

  if (relative[0] == '/') {
    const char* path = pathStart(normalized);
    if (path == nullptr) {
      return false;
    }
    const size_t originLen = static_cast<size_t>(path - normalized);
    const size_t relLen = strlen(relative);
    if (originLen + relLen + 1 > capacity) {
      return false;
    }
    memcpy(out, normalized, originLen);
    memcpy(out + originLen, relative, relLen + 1);
    return !hasSpace(out);
  }

  const size_t baseLen = strlen(normalized);
  const size_t relLen = strlen(relative);
  if (baseLen + 1 + relLen + 1 > capacity) {
    return false;
  }
  snprintf(out, capacity, "%s/%s", normalized, relative);
  return !hasSpace(out);
}

bool manifestUrlFromBase(const char* base, char* out, size_t capacity) {
  return joinUrl(base, "manifest.json", out, capacity);
}

bool isValidSha256Hex(const char* hex) {
  if (hex == nullptr) {
    return false;
  }
  size_t length = 0;
  for (const char* p = hex; *p != '\0'; ++p) {
    if (!isxdigit(static_cast<unsigned char>(*p))) {
      return false;
    }
    ++length;
    if (length > kSha256HexLen) {
      return false;
    }
  }
  return length == kSha256HexLen;
}

bool parseManifestJson(const char* json, size_t length, const char* baseUrl,
                       UpdateManifest& out) {
  memset(&out, 0, sizeof(out));
  if (json == nullptr || length == 0 || baseUrl == nullptr) {
    return false;
  }

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, json, length);
  if (err) {
    return false;
  }

  if (!doc["build"].is<uint32_t>() && !doc["build"].is<int>()) {
    return false;
  }
  if (!doc["size"].is<uint32_t>() && !doc["size"].is<int>()) {
    return false;
  }
  const char* version = doc["version"];
  const char* url = doc["url"];
  const char* sha = doc["sha256"];
  if (version == nullptr || url == nullptr || sha == nullptr) {
    return false;
  }
  if (version[0] == '\0' || strlen(version) > kUpdateVersionMax) {
    return false;
  }
  if (!isValidSha256Hex(sha)) {
    return false;
  }

  const long build = doc["build"].as<long>();
  const long size = doc["size"].as<long>();
  if (build <= 0 || size <= 0) {
    return false;
  }

  char resolved[kUpdateUrlMax + 1];
  if (!joinUrl(baseUrl, url, resolved, sizeof(resolved))) {
    return false;
  }

  out.build = static_cast<uint32_t>(build);
  out.size = static_cast<uint32_t>(size);
  copyBounded(out.version, sizeof(out.version), version);
  copyBounded(out.url, sizeof(out.url), resolved);
  copyBounded(out.sha256, sizeof(out.sha256), sha);
  // Normalize hex to lowercase for stable compare.
  for (char* p = out.sha256; *p != '\0'; ++p) {
    *p = static_cast<char>(tolower(static_cast<unsigned char>(*p)));
  }
  return true;
}

}  // namespace questcam
