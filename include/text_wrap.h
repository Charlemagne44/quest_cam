#pragma once

// Pure text wrapping for the 128x64 OLED. No Arduino dependencies.

namespace questcam {

constexpr int kCharsPerLine = 21;
constexpr int kMaxLines = 6;

// Wraps `text` into at most `maxLines` NUL-terminated lines of at most
// kCharsPerLine characters. Words longer than a line are truncated.
// Returns the number of lines written (0 for empty input).
int wrapText(const char* text, char lines[][kCharsPerLine + 1], int maxLines);

}  // namespace questcam
