#pragma once

#include "quest_store.h"

#include <stddef.h>

struct CaptureMeta {
  const char* questId;
  const char* prompt;
  const char* capturedAt;  // ISO-8601 string, e.g. 2026-10-12T18:24:05Z
  const char* image;       // relative path, e.g. /captures/20261012_000001.jpg
  const char* timeSource;  // "ntp", "browser", or "virtual"
  uint32_t bytes;          // JPEG size, so the gallery need not stat the card
  bool synced;             // deprecated: the card is the only copy now
};

class MetaWriter {
 public:
  // Writes JSON into buffer. Returns bytes written (excluding NUL), or 0 on fail.
  size_t writeToBuffer(const CaptureMeta& meta, char* buffer, size_t capacity) const;

  // Writes the JSON sidecar to the mounted microSD at metaPath. Returns true
  // only if the whole file was written.
  bool writeToFile(const CaptureMeta& meta, const char* metaPath) const;

  // Serial-only fallback (kept for host-side checks and debugging).
  bool writeStub(const CaptureMeta& meta, const char* metaPath) const;
};
