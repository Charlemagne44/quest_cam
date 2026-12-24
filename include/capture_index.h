#pragma once

#include <stddef.h>
#include <stdint.h>

// Pure JSONL capture-index model. The device streams the file; tests use an
// in-memory reader through the same paging function.

namespace questcam {

constexpr size_t kIndexIdMax = 31;
constexpr size_t kIndexQuestIdMax = 15;
constexpr size_t kIndexPromptMax = 95;
// Room for "YYYY-MM-DDTHH:MM:SS+HH:MM" (25) with slack. A too-small field would
// be dropped silently by the parser, so keep this above the local stamp form.
constexpr size_t kIndexTimestampMax = 31;
constexpr size_t kIndexTimeSourceMax = 7;
constexpr size_t kIndexPageMax = 24;
constexpr size_t kIndexLineMax = 384;

struct CaptureIndexEntry {
  char id[kIndexIdMax + 1];
  char questId[kIndexQuestIdMax + 1];
  char prompt[kIndexPromptMax + 1];
  char capturedAt[kIndexTimestampMax + 1];
  char timeSource[kIndexTimeSourceMax + 1];
  uint32_t bytes;
};

// One compact JSON object plus a trailing newline. Returns bytes written
// (including the newline) or 0 when the buffer is too small.
size_t formatIndexLine(const CaptureIndexEntry& entry, char* buffer,
                       size_t capacity);

// Parses one line, newline optional. Returns false on malformed input or a
// missing/oversized id.
bool parseIndexLine(const char* line, size_t length, CaptureIndexEntry& out);

struct IndexReader {
  void* context;
  bool (*reset)(void* context);
  bool (*next)(void* context, const char*& line, size_t& length);
};

struct CapturePage {
  CaptureIndexEntry items[kIndexPageMax];
  size_t count = 0;
  char next[kIndexIdMax + 1] = {0};  // pass as `before`; empty when finished
};

// Streams the newest-first page strictly older than `before` (empty = newest).
// Two forward passes, memory bounded by limit. Returns the number of entries.
size_t pageIndex(IndexReader& reader, size_t limit, const char* before,
                 CapturePage& out);

}  // namespace questcam
