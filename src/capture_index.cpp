#include "capture_index.h"

#include <ArduinoJson.h>
#include <string.h>

namespace questcam {
namespace {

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

}  // namespace

size_t formatIndexLine(const CaptureIndexEntry& entry, char* buffer,
                       size_t capacity) {
  if (buffer == nullptr || capacity < 2) {
    return 0;
  }

  JsonDocument doc;
  doc["id"] = entry.id;
  doc["quest_id"] = entry.questId;
  doc["prompt"] = entry.prompt;
  doc["captured_at"] = entry.capturedAt;
  doc["time_source"] = entry.timeSource;
  doc["bytes"] = entry.bytes;

  const size_t payload = measureJson(doc);
  // payload + newline + NUL
  if (payload + 2 > capacity) {
    return 0;
  }
  const size_t written = serializeJson(doc, buffer, capacity - 1);
  if (written != payload) {
    return 0;
  }
  buffer[written] = '\n';
  return written + 1;
}

bool parseIndexLine(const char* line, size_t length, CaptureIndexEntry& out) {
  if (line == nullptr) {
    return false;
  }
  while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r')) {
    --length;
  }
  if (length == 0 || length > kIndexLineMax) {
    return false;
  }

  char buffer[kIndexLineMax + 1];
  memcpy(buffer, line, length);
  buffer[length] = '\0';

  JsonDocument doc;
  if (deserializeJson(doc, buffer, length)) {
    return false;
  }
  if (!doc.is<JsonObject>()) {
    return false;
  }

  CaptureIndexEntry parsed;
  memset(&parsed, 0, sizeof(parsed));

  const char* id = doc["id"] | "";
  if (id[0] == '\0' ||
      !copyString(parsed.id, sizeof(parsed.id), id)) {
    return false;
  }
  copyString(parsed.questId, sizeof(parsed.questId), doc["quest_id"] | "");
  copyString(parsed.prompt, sizeof(parsed.prompt), doc["prompt"] | "");
  copyString(parsed.capturedAt, sizeof(parsed.capturedAt),
             doc["captured_at"] | "");
  copyString(parsed.timeSource, sizeof(parsed.timeSource),
             doc["time_source"] | "");
  parsed.bytes = doc["bytes"] | 0U;

  out = parsed;
  return true;
}

size_t pageIndex(IndexReader& reader, size_t limit, const char* before,
                 CapturePage& out) {
  // `before` may point into `out.next`; snapshot it before resetting the page.
  char cursor[kIndexIdMax + 1] = {0};
  if (before != nullptr) {
    size_t i = 0;
    while (before[i] != '\0' && i < kIndexIdMax) {
      cursor[i] = before[i];
      ++i;
    }
    cursor[i] = '\0';
  }

  out.count = 0;
  out.next[0] = '\0';

  if (reader.reset == nullptr || reader.next == nullptr) {
    return 0;
  }
  if (limit == 0) {
    limit = 1;
  }
  if (limit > kIndexPageMax) {
    limit = kIndexPageMax;
  }

  const bool hasCursor = cursor[0] != '\0';
  bool foundCursor = !hasCursor;

  // Pass 1: how many entries are strictly older than the cursor?
  if (!reader.reset(reader.context)) {
    return 0;
  }
  size_t older = 0;
  for (;;) {
    const char* line = nullptr;
    size_t length = 0;
    if (!reader.next(reader.context, line, length)) {
      break;
    }
    CaptureIndexEntry entry;
    if (!parseIndexLine(line, length, entry)) {
      continue;
    }
    if (hasCursor && strcmp(entry.id, cursor) == 0) {
      foundCursor = true;
      break;
    }
    ++older;
  }
  if (!foundCursor || older == 0) {
    return 0;
  }

  // Pass 2: copy the last `limit` of those entries, newest first.
  const size_t start = older > limit ? older - limit : 0;
  const size_t wanted = older - start;
  if (!reader.reset(reader.context)) {
    return 0;
  }

  size_t ordinal = 0;
  for (;;) {
    const char* line = nullptr;
    size_t length = 0;
    if (!reader.next(reader.context, line, length)) {
      break;
    }
    CaptureIndexEntry entry;
    if (!parseIndexLine(line, length, entry)) {
      continue;
    }
    if (hasCursor && strcmp(entry.id, cursor) == 0) {
      break;
    }
    if (ordinal >= start) {
      const size_t slot = older - 1 - ordinal;
      if (slot < limit) {
        out.items[slot] = entry;
      }
    }
    ++ordinal;
  }

  out.count = wanted;
  if (start > 0 && out.count > 0) {
    copyString(out.next, sizeof(out.next), out.items[out.count - 1].id);
  }
  return out.count;
}

}  // namespace questcam
