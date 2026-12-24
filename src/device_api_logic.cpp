#include "device_api_logic.h"

#include <ctype.h>
#include <string.h>

namespace questcam {
namespace {

bool copyStem(const char* source, size_t length, char* out, size_t capacity) {
  if (out == nullptr || capacity == 0 || length + 1 > capacity) {
    return false;
  }
  for (size_t i = 0; i < length; ++i) {
    out[i] = source[i];
  }
  out[length] = '\0';
  return true;
}

}  // namespace

bool isValidCaptureStem(const char* stem) {
  if (stem == nullptr) {
    return false;
  }
  const size_t length = strlen(stem);
  if (length == 0 || length > kCaptureStemMaxBytes) {
    return false;
  }
  for (size_t i = 0; i < length; ++i) {
    const unsigned char c = static_cast<unsigned char>(stem[i]);
    if (!(isalnum(c) || c == '_' || c == '-')) {
      return false;
    }
  }
  return true;
}

bool parseCaptureArgument(const char* argument, char* out, size_t capacity) {
  if (argument == nullptr) {
    return false;
  }
  const size_t length = strlen(argument);
  constexpr char kSuffix[] = ".jpg";
  constexpr size_t kSuffixLength = sizeof(kSuffix) - 1;
  if (length <= kSuffixLength ||
      memcmp(argument + length - kSuffixLength, kSuffix, kSuffixLength) != 0) {
    return false;
  }
  const size_t stemLength = length - kSuffixLength;
  if (stemLength > kCaptureStemMaxBytes) {
    return false;
  }
  if (out != nullptr && capacity != 0) {
    out[0] = '\0';
  }
  if (!copyStem(argument, stemLength, out, capacity)) {
    return false;
  }
  return isValidCaptureStem(out);
}

size_t clampCaptureLimit(int requested, size_t fallback, size_t maximum) {
  if (maximum == 0) {
    return 0;
  }
  if (requested <= 0) {
    return fallback > maximum ? maximum : fallback;
  }
  const size_t value = static_cast<size_t>(requested);
  return value > maximum ? maximum : value;
}

}  // namespace questcam
