#pragma once

#include <stddef.h>

// Transport-neutral request validation shared by the firmware and host tests.
// Keeping these rules out of DeviceApi makes the security-sensitive parts
// testable without an ESP32, WebServer, or SD card.

namespace questcam {

constexpr size_t kCaptureStemMaxBytes = 48;

// True when `stem` is a non-empty capture id containing only [A-Za-z0-9_-].
bool isValidCaptureStem(const char* stem);

// Validates a `/captures/<arg>` path argument, which must end in `.jpg` and
// contain a valid stem. Copies the stem (without the suffix) to `out`.
bool parseCaptureArgument(const char* argument, char* out, size_t capacity);

// Applies the API's default and upper bound to a requested page size.
size_t clampCaptureLimit(int requested, size_t fallback, size_t maximum);

}  // namespace questcam
