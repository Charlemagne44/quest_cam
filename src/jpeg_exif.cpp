#include "jpeg_exif.h"

namespace questcam {

size_t buildExifOrientationSegment(uint8_t orientation, uint8_t* out,
                                   size_t capacity) {
  if (out == nullptr || capacity < kExifOrientationSegmentBytes ||
      orientation < 1 || orientation > 8) {
    return 0;
  }

  const uint8_t segment[kExifOrientationSegmentBytes] = {
      // SOI-following APP1 marker and segment length (34 = 0x0022).
      0xFF, 0xE1, 0x00, 0x22,
      // "Exif\0\0"
      'E', 'x', 'i', 'f', 0x00, 0x00,
      // TIFF header: little-endian ("II"), 42, offset of IFD0 = 8.
      'I', 'I', 0x2A, 0x00, 0x08, 0x00, 0x00, 0x00,
      // IFD0: one entry.
      0x01, 0x00,
      // Tag 0x0112 (Orientation), type 3 (SHORT), count 1, value (LE, padded).
      0x12, 0x01, 0x03, 0x00, 0x01, 0x00, 0x00, 0x00,
      orientation, 0x00, 0x00, 0x00,
      // Next IFD offset: none.
      0x00, 0x00, 0x00, 0x00,
  };

  for (size_t i = 0; i < kExifOrientationSegmentBytes; ++i) {
    out[i] = segment[i];
  }
  return kExifOrientationSegmentBytes;
}

}  // namespace questcam
