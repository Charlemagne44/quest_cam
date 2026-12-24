#pragma once

#include <stddef.h>
#include <stdint.h>

namespace questcam {

// Builds the paired microSD paths for a capture:
//
//   "2026-10-12T00:00:00Z", 42
//     -> /captures/capture_20261012_000042.jpg
//     -> /captures/capture_20261012_000042.json
//
// Falls back to a 00000000 date segment when the timestamp prefix is not a
// valid YYYY-MM-DD date. Buffers are always NUL-terminated when capacity > 0.
void buildCapturePaths(const char* capturedAtIso, uint32_t sequence,
                       char* jpgPath, size_t jpgCapacity,
                       char* metaPath, size_t metaCapacity);

}  // namespace questcam
