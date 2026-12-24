#include "display_view.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

#include "text_wrap.h"

namespace {

Adafruit_SSD1306 gDisplay(kOledWidth, kOledHeight, &Wire, -1);

constexpr int kLineHeight = 10;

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
