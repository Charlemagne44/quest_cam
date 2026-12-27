#include "display_view.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <string.h>

#include "qrcodegen.h"
#include "text_wrap.h"

namespace {

Adafruit_SSD1306 gDisplay(kOledWidth, kOledHeight, &Wire, -1);

constexpr int kLineHeight = 10;

// QR layout: URL payloads fit version 2 (25x25 modules), rendered at 2 px per
// module on a white background (dark modules = pixels off). With a caption the
// code sits in the left 66 px (8 px = four modules of left quiet zone for a
// version 2 code); the right column holds 10 characters per line.
constexpr int kQrMaxVersion = 2;
constexpr int kQrScale = 2;
constexpr int kQrPanelRightEdge = 66;
constexpr int kQrCaptionX = 68;
constexpr int kQrCaptionChars = 10;
constexpr int kQrCaptionLineHeight = 9;
constexpr int kQrCaptionMaxLines = 7;

void addCaptionLine(char lines[][kQrCaptionChars + 1], int maxLines,
                    int& count, const char* text, int length) {
  if (count >= maxLines || length <= 0) {
    return;
  }
  if (length > kQrCaptionChars) {
    length = kQrCaptionChars;
  }
  memcpy(lines[count], text, static_cast<size_t>(length));
  lines[count][length] = '\0';
  ++count;
}

void wrapCaptionSegment(const char* segment, int length,
                        char lines[][kQrCaptionChars + 1], int maxLines,
                        int& count) {
  int offset = 0;
  while (offset < length && count < maxLines) {
    const int remaining = length - offset;
    int take = remaining > kQrCaptionChars ? kQrCaptionChars : remaining;
    if (remaining > kQrCaptionChars) {
      // Prefer a natural break (after a hyphen/space, or before a camel-case
      // capital) so AP names and passwords split readably.
      int split = 0;
      for (int i = 0; i < kQrCaptionChars; ++i) {
        const char c = segment[offset + i];
        if (c == '-' || c == ' ') {
          split = i + 1;
        }
      }
      if (split == 0) {
        for (int i = 1; i < take; ++i) {
          const char prev = segment[offset + i - 1];
          const char cur = segment[offset + i];
          const bool prevLower = prev >= 'a' && prev <= 'z';
          const bool startsCode =
              (cur >= 'A' && cur <= 'Z') || (cur >= '0' && cur <= '9');
          if (prevLower && startsCode) {
            split = i;
            break;
          }
        }
      }
      if (split > 0 && split < take) {
        take = split;
      }
    }
    addCaptionLine(lines, maxLines, count, segment + offset, take);
    offset += take;
    if (offset < length && segment[offset] == ' ') {
      ++offset;
    }
  }
}

int wrapCaption(const char* caption, char lines[][kQrCaptionChars + 1],
                int maxLines) {
  if (caption == nullptr || caption[0] == '\0' || maxLines <= 0) {
    return 0;
  }
  int count = 0;
  const char* p = caption;
  while (*p != '\0' && count < maxLines) {
    const int segmentLength = static_cast<int>(strcspn(p, "\n"));
    wrapCaptionSegment(p, segmentLength, lines, maxLines, count);
    p += segmentLength;
    if (*p == '\n') {
      ++p;
    }
  }
  return count;
}

}  // namespace

bool DisplayView::begin() {
  // XIAO: SDA=D4 (GPIO5), SCL=D5 (GPIO6) per wiring map.
  Wire.begin(D4, D5);
  hasHardware_ = gDisplay.begin(SSD1306_SWITCHCAPVCC, kOledAddress);
  if (!hasHardware_) {
    Serial.println("DisplayView: OLED not found — using Serial mock");
    return true;
  }
  gDisplay.clearDisplay();
  gDisplay.setTextColor(SSD1306_WHITE);
  gDisplay.setTextSize(1);
  Serial.println("DisplayView: OLED ready");
  return true;
}

void DisplayView::logLines(const char* title, const char* body) {
  Serial.println(F("---- display ----"));
  if (title) {
    Serial.println(title);
  }
  if (body) {
    Serial.println(body);
  }
  Serial.println(F("-----------------"));
}

void DisplayView::paintWrapped(const char* title, const char* body) {
  logLines(title, body);

  if (!hasHardware_) {
    return;
  }

  char lines[questcam::kMaxLines][questcam::kCharsPerLine + 1];
  int lineCount = 0;

  gDisplay.clearDisplay();
  gDisplay.setTextSize(1);
  gDisplay.setTextColor(SSD1306_WHITE);

  int y = 0;
  if (title && title[0]) {
    gDisplay.setCursor(0, y);
    gDisplay.println(title);
    y += kLineHeight;
  }

  lineCount = questcam::wrapText(body, lines, questcam::kMaxLines);
  for (int i = 0; i < lineCount && y < kOledHeight; ++i) {
    gDisplay.setCursor(0, y);
    gDisplay.println(lines[i]);
    y += kLineHeight;
  }
  gDisplay.display();
}

void DisplayView::showQuest(const Quest& quest) {
  char title[24];
  snprintf(title, sizeof(title), "Quest %s", quest.id ? quest.id : "?");
  paintWrapped(title, quest.prompt);
}

void DisplayView::showFree() {
  paintWrapped("Free shoot", "No prompt. Hold the button for the quest.");
}

void DisplayView::showStatus(const char* line1, const char* line2) {
  logLines(line1, line2);

  if (!hasHardware_) {
    return;
  }

  gDisplay.clearDisplay();
  gDisplay.setTextSize(1);
  gDisplay.setTextColor(SSD1306_WHITE);
  gDisplay.setCursor(0, 16);
  if (line1) {
    gDisplay.println(line1);
  }
  gDisplay.setCursor(0, 32);
  if (line2) {
    gDisplay.println(line2);
  }
  gDisplay.display();
}

bool DisplayView::showQr(const char* payload, const char* caption) {
  Serial.println(F("---- display ----"));
  Serial.print(F("QR: "));
  Serial.println(payload != nullptr ? payload : "");
  if (caption != nullptr && caption[0] != '\0') {
    Serial.println(caption);
  }
  Serial.println(F("-----------------"));

  if (payload == nullptr || payload[0] == '\0') {
    return false;
  }

  uint8_t temp[qrcodegen_BUFFER_LEN_FOR_VERSION(kQrMaxVersion)];
  uint8_t code[qrcodegen_BUFFER_LEN_FOR_VERSION(kQrMaxVersion)];
  if (!qrcodegen_encodeText(payload, temp, code, qrcodegen_Ecc_MEDIUM, 1,
                            kQrMaxVersion, qrcodegen_Mask_AUTO, true)) {
    Serial.println("DisplayView: QR payload too long for OLED");
    return false;
  }
  if (!hasHardware_) {
    return true;
  }

  const int modules = qrcodegen_getSize(code);
  const int qrSize = modules * kQrScale;
  const int qrY = (kOledHeight - qrSize) / 2;
  const bool hasCaption = caption != nullptr && caption[0] != '\0';
  const int qrX = hasCaption ? (kQrPanelRightEdge - qrSize) / 2
                             : (kOledWidth - qrSize) / 2;

  // Monochrome OLEDs scan better dark-on-light: light the whole panel and
  // draw dark modules as unlit pixels, leaving a white quiet zone around.
  gDisplay.fillScreen(SSD1306_WHITE);
  for (int y = 0; y < modules; ++y) {
    int runStart = -1;
    for (int x = 0; x <= modules; ++x) {
      const bool dark =
          x < modules && qrcodegen_getModule(code, x, y);
      if (dark && runStart < 0) {
        runStart = x;
      } else if (!dark && runStart >= 0) {
        gDisplay.fillRect(qrX + runStart * kQrScale, qrY + y * kQrScale,
                          (x - runStart) * kQrScale, kQrScale, SSD1306_BLACK);
        runStart = -1;
      }
    }
  }

  if (hasCaption) {
    char lines[kQrCaptionMaxLines][kQrCaptionChars + 1];
    const int lineCount = wrapCaption(caption, lines, kQrCaptionMaxLines);
    gDisplay.setTextSize(1);
    gDisplay.setTextColor(SSD1306_BLACK);
    int y = 1;
    for (int i = 0; i < lineCount; ++i) {
      gDisplay.setCursor(kQrCaptionX, y);
      gDisplay.print(lines[i]);
      y += kQrCaptionLineHeight;
    }
  }
  gDisplay.display();
  gDisplay.setTextColor(SSD1306_WHITE);
  return true;
}

void DisplayView::clear() {
  if (hasHardware_) {
    gDisplay.clearDisplay();
    gDisplay.display();
  }
}

void DisplayView::sleep() {
  if (hasHardware_) {
    gDisplay.clearDisplay();
    gDisplay.display();
    gDisplay.ssd1306_command(SSD1306_DISPLAYOFF);
  }
}

void DisplayView::wake() {
  if (hasHardware_) {
    gDisplay.ssd1306_command(SSD1306_DISPLAYON);
  }
}
