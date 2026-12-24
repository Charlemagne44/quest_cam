#pragma once

#include <stddef.h>
#include <stdint.h>

// Pure helpers for the OTA manifest contract. No Arduino networking — host
// tests cover URL join, SHA-256 hex checks, and JSON parse.

namespace questcam {

constexpr size_t kUpdateUrlMax = 256;
constexpr size_t kUpdateVersionMax = 32;
constexpr size_t kSha256HexLen = 64;

struct UpdateManifest {
  uint32_t build = 0;
  uint32_t size = 0;
  char version[kUpdateVersionMax + 1] = {0};
  char url[kUpdateUrlMax + 1] = {0};
  char sha256[kSha256HexLen + 1] = {0};
};

// Trims ASCII whitespace, requires http(s)://, rejects spaces and overlong
// values. Strips a single trailing slash so "{base}/manifest.json" is stable.
bool normalizeBaseUrl(const char* in, char* out, size_t capacity);

// Joins base + relative. Absolute http(s) relatives win. Root-relative paths
// keep the base scheme/host; everything else appends after a '/'.
bool joinUrl(const char* base, const char* relative, char* out, size_t capacity);

// {normalizedBase}/manifest.json
bool manifestUrlFromBase(const char* base, char* out, size_t capacity);

bool isValidSha256Hex(const char* hex);

// Parses the host JSON into `out`, resolving `url` against `baseUrl`.
bool parseManifestJson(const char* json, size_t length, const char* baseUrl,
                       UpdateManifest& out);

inline bool isNewerBuild(uint32_t remote, uint32_t local) {
  return remote > local;
}

}  // namespace questcam
