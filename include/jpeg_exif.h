#pragma once

#include <stddef.h>
#include <stdint.h>

// Pure helpers for tagging a JPEG with an EXIF Orientation so viewers rotate
// it on display. Kept free of Arduino headers so the byte layout can be unit
// tested on the host.

namespace questcam {

// Size of the APP1 (Exif) segment written by buildExifOrientationSegment():
// FF E1, length, "Exif\0\0", TIFF header, one IFD entry, and the next-IFD offset.
constexpr size_t kExifOrientationSegmentBytes = 36;

// Writes an APP1 segment whose only tag is Orientation (0x0112) with the given
// value (1..8, EXIF semantics; 6 = rotate 90 degrees clockwise for display).
// Insert it immediately after the JPEG SOI marker (FF D8).
// Returns kExifOrientationSegmentBytes, or 0 if the value is out of range or
// the buffer is too small.
size_t buildExifOrientationSegment(uint8_t orientation, uint8_t* out,
                                   size_t capacity);

}  // namespace questcam
