#pragma once

#include <Arduino.h>
#include <FS.h>
#include <SD.h>

#include "capture_index.h"

// SD-backed capture index. The JSONL file is append-only during normal use and
// only rewritten for deletes or a rebuild, so a power loss costs at most the
// newest line (recoverable with a rebuild).

class CaptureIndexStore {
 public:
  // Mounts are owned by CaptureService; this only checks that the card is up
  // and creates the index when it is missing.
  bool begin();

  bool append(const questcam::CaptureIndexEntry& entry);

  // Newest-first page. Returns 0 when the index is empty or the cursor is gone.
  size_t page(size_t limit, const char* before, questcam::CapturePage& out);

  bool remove(const char* id);

  // Rebuilds from the sidecar files. Returns the number of entries written.
  size_t rebuild();

  size_t count() const { return count_; }
  bool ready() const { return ready_; }
  const char* lastError() const { return error_; }

 private:
  bool parseSidecarFile(File& file, const char* basename,
                        questcam::CaptureIndexEntry& out);
  size_t countLines();
  void setError(const char* text);

  size_t count_ = 0;
  bool ready_ = false;
  char error_[48] = {0};
};
