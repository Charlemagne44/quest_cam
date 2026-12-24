// Stage 2 bring-up, step 1: prove the board is alive and USB serial works.
//
// No wiring and no soldered headers required. Plug the XIAO into USB-C and run:
//
//   pio run -e bringup_board -t upload
//   pio device monitor -e bringup_board
//
// Expected: a chip/flash/PSRAM summary, then the user LED (GPIO21, active LOW)
// blinks at 1 Hz and an "alive" line appears every 5 s.

#include <Arduino.h>
#include <esp_system.h>

namespace {

constexpr uint8_t kLedPin = 21;  // XIAO user LED; active LOW. Also SD CS later.
constexpr uint32_t kBlinkMs = 500;
constexpr uint32_t kReportMs = 5000;

const char* resetReasonName(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON:
      return "power-on";
    case ESP_RST_EXT:
      return "external pin";
    case ESP_RST_SW:
      return "software restart";
    case ESP_RST_PANIC:
      return "panic / exception";
    case ESP_RST_INT_WDT:
      return "interrupt watchdog";
    case ESP_RST_TASK_WDT:
      return "task watchdog";
    case ESP_RST_WDT:
      return "other watchdog";
    case ESP_RST_DEEPSLEEP:
      return "deep-sleep wake";
    case ESP_RST_BROWNOUT:
      return "BROWNOUT (supply voltage sagged)";
    case ESP_RST_SDIO:
      return "SDIO";
    default:
      return "unknown";
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);

  // USB CDC: give the host a few seconds to open the port, but never block
  // forever when the board is powered from a charger instead of a computer.
  const uint32_t waitStart = millis();
  while (!Serial && millis() - waitStart < 3000) {
    delay(10);
  }

  Serial.println();
  Serial.println(F("=== Quest Camera / board sanity ==="));
  Serial.printf("chip:       %s rev %d, %d core(s) @ %lu MHz\n",
                ESP.getChipModel(), ESP.getChipRevision(),
                ESP.getChipCores(),
                static_cast<unsigned long>(getCpuFrequencyMhz()));
  Serial.printf("flash:      %lu MB\n",
                static_cast<unsigned long>(ESP.getFlashChipSize() / (1024UL * 1024UL)));
  Serial.printf("psram:      %s (%lu bytes free of %lu)\n",
                psramFound() ? "found" : "NOT FOUND",
                static_cast<unsigned long>(ESP.getFreePsram()),
                static_cast<unsigned long>(ESP.getPsramSize()));
  Serial.printf("free heap:  %lu bytes\n",
                static_cast<unsigned long>(ESP.getFreeHeap()));
  Serial.printf("reset:      %s\n", resetReasonName(esp_reset_reason()));

  pinMode(kLedPin, OUTPUT);
  digitalWrite(kLedPin, HIGH);  // HIGH = LED off on the XIAO.

  Serial.println(F("LED heartbeat: GPIO21 (active LOW)."));
  Serial.println(F("If you can read this, USB + toolchain are working."));
  Serial.println(F("This sketch does not touch the SD card, so GPIO21 is safe."));
}

void loop() {
  static uint32_t lastBlink = 0;
  static uint32_t lastReport = 0;
  static bool ledOn = false;
  const uint32_t now = millis();

  if (now - lastBlink >= kBlinkMs) {
    lastBlink = now;
    ledOn = !ledOn;
    digitalWrite(kLedPin, ledOn ? LOW : HIGH);
  }

  if (now - lastReport >= kReportMs) {
    lastReport = now;
    Serial.printf("alive: uptime %lu s, heap %lu bytes, psram free %lu bytes\n",
                  static_cast<unsigned long>(now / 1000),
                  static_cast<unsigned long>(ESP.getFreeHeap()),
                  static_cast<unsigned long>(ESP.getFreePsram()));
  }
}
