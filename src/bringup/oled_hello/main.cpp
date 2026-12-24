// Stage 2 bring-up, step 3: SSD1306 OLED on the XIAO's I2C bus.
//
// Wiring (XIAO labels, not GPIO numbers):
//   OLED GND -> GND
//   OLED VCC -> 3V3   (never 5V on these bare modules)
//   OLED SDA -> D4    (GPIO5)
//   OLED SCL -> D5    (GPIO6)
//
// Run:
//   pio run -e bringup_oled -t upload
//   pio device monitor -e bringup_oled
//
// The sketch scans I2C, probes 0x3C and 0x3D, then draws a live screen so you
// can tell "wired wrong" from "found but wrong geometry".

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <Wire.h>

namespace {

constexpr uint8_t kSdaPin = D4;  // GPIO5
constexpr uint8_t kSclPin = D5;  // GPIO6
constexpr int kWidth = 128;
constexpr int kHeight = 64;  // 0.96" modules are 64; use 32 for a 0.91" module.
constexpr uint8_t kCandidates[] = {0x3C, 0x3D};

Adafruit_SSD1306 gDisplay(kWidth, kHeight, &Wire, -1);
uint8_t gAddress = 0;

bool probe(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

void scanBus() {
  Serial.println(F("I2C scan:"));
  int found = 0;
  for (uint8_t address = 1; address < 127; ++address) {
    if (probe(address)) {
      Serial.printf("  device at 0x%02X\n", address);
      ++found;
    }
  }
  if (found == 0) {
    Serial.println(F("  nothing responded"));
  }
}

void drawSplash() {
  gDisplay.clearDisplay();
  gDisplay.setTextSize(1);
  gDisplay.setTextColor(SSD1306_WHITE);
  gDisplay.setCursor(0, 0);
  gDisplay.println(F("Quest Camera"));
  gDisplay.println(F("OLED OK"));
  gDisplay.printf("addr 0x%02X\n", gAddress);
  gDisplay.println(F("SDA D4  SCL D5"));
  gDisplay.display();
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println(F("=== Quest Camera / OLED bring-up ==="));
  Serial.println(F("GND->GND  VCC->3V3  SDA->D4  SCL->D5"));

  Wire.begin(kSdaPin, kSclPin);
  Wire.setClock(400000);
  delay(100);  // some modules need a moment after power-up
  scanBus();

  for (uint8_t candidate : kCandidates) {
    if (!probe(candidate)) {
      continue;
    }
    if (gDisplay.begin(SSD1306_SWITCHCAPVCC, candidate)) {
      gAddress = candidate;
      break;
    }
    Serial.printf("0x%02X responded but SSD1306 init failed\n", candidate);
  }

  if (gAddress == 0) {
    Serial.println(F("No usable OLED found."));
    Serial.println(F("Check: 3V3 (not 5V), GND, and that SDA/SCL are not swapped."));
    Serial.println(F("Some modules label the pins in a different order: read the board."));
    Serial.println(F("Still nothing? The module may be 0x3D or the I2C pull-ups may be missing."));
    return;
  }

  Serial.printf("OLED online at 0x%02X (%dx%d)\n", gAddress, kWidth, kHeight);
  drawSplash();
}

void loop() {
  if (gAddress == 0) {
    // Keep rescanning so you can fix wiring while the board runs.
    static uint32_t lastScan = 0;
    if (millis() - lastScan >= 5000) {
      lastScan = millis();
      Serial.println(F("Rescanning I2C..."));
      scanBus();
    }
    return;
  }

  static uint32_t lastDraw = 0;
  static uint32_t seconds = 0;
  if (millis() - lastDraw >= 1000) {
    lastDraw = millis();
    ++seconds;

    gDisplay.clearDisplay();
    gDisplay.setTextSize(1);
    gDisplay.setTextColor(SSD1306_WHITE);
    gDisplay.setCursor(0, 0);
    gDisplay.println(F("Quest Camera"));
    gDisplay.printf("OLED 0x%02X\n", gAddress);
    gDisplay.printf("uptime %lus\n", static_cast<unsigned long>(seconds));
    gDisplay.println(F("SDA D4  SCL D5"));

    // A moving bar proves the display is being refreshed, not just powered.
    const int barWidth = static_cast<int>((seconds * 8) % 128);
    gDisplay.drawRect(0, 52, 128, 10, SSD1306_WHITE);
    gDisplay.fillRect(1, 53, barWidth, 8, SSD1306_WHITE);
    gDisplay.display();
  }
}
