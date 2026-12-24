// Stage 2 bring-up, step 4: tactile shutter button on D0.
//
// Wiring: one side of the button to D0 (GPIO1), the other side to GND.
// The firmware enables the internal pull-up, so released = HIGH, pressed = LOW.
//
// Run:
//   pio run -e bringup_button -t upload
//   pio device monitor -e bringup_button
//
// No button handy? Touch a jumper wire from D0 to GND to simulate a press.

#include <Arduino.h>

namespace {

constexpr uint8_t kButtonPin = D0;  // GPIO1
constexpr uint32_t kDebounceMs = 25;

bool gStableHigh = true;  // pull-up: HIGH = released
uint32_t gLastEdgeMs = 0;
uint32_t gPressCount = 0;
uint32_t gPressStartMs = 0;

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(kButtonPin, INPUT_PULLUP);
  delay(10);
  gStableHigh = digitalRead(kButtonPin) == HIGH;

  Serial.println();
  Serial.println(F("=== Quest Camera / button bring-up ==="));
  Serial.println(F("Button between D0 and GND. Press = LOW."));
  Serial.printf("Level at boot: %s\n",
                gStableHigh ? "HIGH (released)" : "LOW (pressed or shorted)");

  if (!gStableHigh) {
    Serial.println(F("If nothing is touching the button, D0 is shorted to GND."));
    Serial.println(F("Check for a stray wire between D0 and the GND rail."));
  }
}

void loop() {
  const bool rawHigh = digitalRead(kButtonPin) == HIGH;
  const uint32_t now = millis();

  if (rawHigh == gStableHigh || now - gLastEdgeMs < kDebounceMs) {
    return;
  }

  gStableHigh = rawHigh;
  gLastEdgeMs = now;

  if (!rawHigh) {
    gPressStartMs = now;
    ++gPressCount;
    Serial.printf("#%lu down at %lu ms\n",
                  static_cast<unsigned long>(gPressCount),
                  static_cast<unsigned long>(now));
  } else {
    Serial.printf("#%lu up after %lu ms\n",
                  static_cast<unsigned long>(gPressCount),
                  static_cast<unsigned long>(now - gPressStartMs));
  }
}
