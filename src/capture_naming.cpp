#include "capture_naming.h"

#include <stdio.h>
#include <string.h>

#include "gregorian.h"

namespace questcam {
namespace {

bool extractCompactDate(const char* iso, char out[9]) {
  if (iso == nullptr) {
    return false;
  }
  for (size_t i = 0; i < 10; ++i) {
    if (iso[i] == '\0') {
      return false;
    }
  }
  if (iso[4] != '-' || iso[7] != '-') {
    return false;
  }

  const uint16_t year = static_cast<uint16_t>(
      (iso[0] - '0') * 1000 + (iso[1] - '0') * 100 + (iso[2] - '0') * 10 +
      (iso[3] - '0'));
  const uint8_t month =
      static_cast<uint8_t>((iso[5] - '0') * 10 + (iso[6] - '0'));
  const uint8_t day =
      static_cast<uint8_t>((iso[8] - '0') * 10 + (iso[9] - '0'));

  for (size_t i = 0; i < 10; ++i) {
    if (i == 4 || i == 7) {
      continue;
    }
    if (iso[i] < '0' || iso[i] > '9') {
      return false;
    }
  }
  if (!isValidDate(year, month, day)) {
    return false;
  }

  size_t outIndex = 0;
  for (size_t i = 0; i < 10; ++i) {
    if (i == 4 || i == 7) {
      continue;
    }
    out[outIndex++] = iso[i];
  }
  out[outIndex] = '\0';
  return true;
}

}  // namespace

void buildCapturePaths(const char* capturedAtIso, uint32_t sequence,
                       char* jpgPath, size_t jpgCapacity, char* metaPath,
                       size_t metaCapacity) {
  char compactDate[9];
  if (!extractCompactDate(capturedAtIso, compactDate)) {
    strncpy(compactDate, "00000000", sizeof(compactDate) - 1);
    compactDate[sizeof(compactDate) - 1] = '\0';
  }

  if (jpgPath != nullptr && jpgCapacity > 0) {
    snprintf(jpgPath, jpgCapacity, "/captures/capture_%s_%06lu.jpg",
             compactDate, static_cast<unsigned long>(sequence));
  }
  if (metaPath != nullptr && metaCapacity > 0) {
    snprintf(metaPath, metaCapacity, "/captures/capture_%s_%06lu.json",
             compactDate, static_cast<unsigned long>(sequence));
  }
}

}  // namespace questcam
