#include "text_wrap.h"

#include <string.h>

namespace questcam {

int wrapText(const char* text, char lines[][kCharsPerLine + 1], int maxLines) {
  if (lines == nullptr || maxLines <= 0) {
    return 0;
  }
  if (maxLines > kMaxLines) {
    maxLines = kMaxLines;
  }
  if (text == nullptr || text[0] == '\0') {
    return 0;
  }

  int lineCount = 0;

  char word[kCharsPerLine + 1];
  size_t wordLen = 0;
  char current[kCharsPerLine + 1];
  current[0] = '\0';
  size_t currentLen = 0;

  auto flushLine = [&]() {
    if (lineCount >= maxLines) {
      return;
    }
    strncpy(lines[lineCount], current, kCharsPerLine);
    lines[lineCount][kCharsPerLine] = '\0';
    ++lineCount;
    current[0] = '\0';
    currentLen = 0;
  };

  auto appendWord = [&]() {
    if (wordLen == 0) {
      return;
    }
    word[wordLen] = '\0';
    const size_t need = (currentLen == 0) ? wordLen : wordLen + 1;
    if (currentLen + need > static_cast<size_t>(kCharsPerLine)) {
      flushLine();
    }
    if (lineCount >= maxLines) {
      wordLen = 0;
      return;
    }
    if (currentLen == 0) {
      strncpy(current, word, kCharsPerLine);
      currentLen = wordLen;
      current[currentLen] = '\0';
    } else {
      current[currentLen++] = ' ';
      strncpy(current + currentLen, word, kCharsPerLine - currentLen);
      currentLen += wordLen;
      current[currentLen] = '\0';
    }
    wordLen = 0;
  };

  for (const char* p = text; *p; ++p) {
    if (*p == ' ' || *p == '\n' || *p == '\t') {
      appendWord();
      if (*p == '\n') {
        flushLine();
      }
      continue;
    }
    if (wordLen < static_cast<size_t>(kCharsPerLine)) {
      word[wordLen++] = *p;
    }
  }
  appendWord();
  if (currentLen > 0) {
    flushLine();
  }
  return lineCount;
}

}  // namespace questcam
