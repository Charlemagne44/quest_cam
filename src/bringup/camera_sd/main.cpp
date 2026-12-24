// Stage 2 bring-up, step 2: camera -> microSD, with no other wiring.
//
// The camera and SD slot are on the Sense expansion board. Insert a FAT32
// microSD card (<= 32 GB) and run:
//
//   pio run -e bringup_camera_sd -t upload
//   pio device monitor -e bringup_camera_sd
//
// The sketch takes one photo at boot, then another for every "c" or Enter you
// send. Files land in the card root as /capture_000.jpg, /capture_001.jpg, ...
//
// Camera pins are the XIAO ESP32S3 Sense map (same as Seeed's camera_pins.h):
//   XCLK 10, SIOD/SIOC 40/39, Y9..Y2 48/11/12/14/16/18/17/15,
//   VSYNC 38, HREF 47, PCLK 13.
// SD is SPI: CS 21, SCK 7 (D8), MISO 8 (D9), MOSI 9 (D10).

#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>

#include "esp_camera.h"

namespace {

// Camera (OV2640/OV3660 on the Sense board).
constexpr int kPwdnPin = -1;
constexpr int kResetPin = -1;
constexpr int kXclkPin = 10;
constexpr int kSiodPin = 40;
constexpr int kSiocPin = 39;
constexpr int kY9Pin = 48;
constexpr int kY8Pin = 11;
constexpr int kY7Pin = 12;
constexpr int kY6Pin = 14;
constexpr int kY5Pin = 16;
constexpr int kY4Pin = 18;
constexpr int kY3Pin = 17;
constexpr int kY2Pin = 15;
constexpr int kVsyncPin = 38;
constexpr int kHrefPin = 47;
constexpr int kPclkPin = 13;

// microSD on the Sense expansion board.
constexpr int kSdCsPin = 21;
constexpr int kSdSckPin = 7;   // D8
constexpr int kSdMisoPin = 8;  // D9
constexpr int kSdMosiPin = 9;  // D10

constexpr uint32_t kSdFrequency = 4000000;
constexpr int kJpegQuality = 12;  // 0..63, lower is better/larger

bool gCameraReady = false;
bool gSdReady = false;
uint16_t gNextFile = 0;

const char* cameraErrorName(esp_err_t err) {
  switch (err) {
    case ESP_OK:
      return "ok";
    case ESP_ERR_CAMERA_NOT_DETECTED:
      return "camera not detected (FPC cable / latch / pins)";
    case ESP_ERR_CAMERA_FAILED_TO_SET_FRAME_SIZE:
      return "failed to set frame size";
    case ESP_ERR_CAMERA_FAILED_TO_SET_OUT_FORMAT:
      return "failed to set output format";
    case ESP_ERR_CAMERA_NOT_SUPPORTED:
      return "not supported";
    default:
      return "unknown";
  }
}

bool initCamera() {
  camera_config_t config = {};
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_pwdn = kPwdnPin;
  config.pin_reset = kResetPin;
  config.pin_xclk = kXclkPin;
  config.pin_sccb_sda = kSiodPin;
  config.pin_sccb_scl = kSiocPin;
  config.pin_d7 = kY9Pin;
  config.pin_d6 = kY8Pin;
  config.pin_d5 = kY7Pin;
  config.pin_d4 = kY6Pin;
  config.pin_d3 = kY5Pin;
  config.pin_d2 = kY4Pin;
  config.pin_d1 = kY3Pin;
  config.pin_d0 = kY2Pin;
  config.pin_vsync = kVsyncPin;
  config.pin_href = kHrefPin;
  config.pin_pclk = kPclkPin;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.jpeg_quality = kJpegQuality;
  config.fb_count = 1;
  config.sccb_i2c_port = -1;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_VGA;  // 640x480, plenty for a test
    config.fb_location = CAMERA_FB_IN_PSRAM;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  } else {
    Serial.println(F("WARNING: no PSRAM; falling back to QVGA in DRAM."));
    Serial.println(F("Check board_build.arduino.memory_type = qio_opi."));
    config.frame_size = FRAMESIZE_QVGA;  // 320x240
    config.fb_location = CAMERA_FB_IN_DRAM;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  }

  const esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("esp_camera_init failed: 0x%04X (%s)\n", err,
                  cameraErrorName(err));
    return false;
  }

  sensor_t* sensor = esp_camera_sensor_get();
  if (sensor != nullptr) {
    Serial.printf("sensor: PID 0x%02X, VER 0x%02X\n", sensor->id.PID,
                  sensor->id.VER);
  }
  return true;
}

bool initSd() {
  SPI.begin(kSdSckPin, kSdMisoPin, kSdMosiPin, kSdCsPin);
  if (!SD.begin(kSdCsPin, SPI, kSdFrequency)) {
    Serial.println(F("SD.begin failed."));
    Serial.println(F("Card must be FAT32, <= 32 GB, pushed in until it clicks."));
    Serial.println(F("Also check the Sense board is fully seated on the XIAO."));
    return false;
  }

  const uint8_t cardType = SD.cardType();
  const char* typeName = "UNKNOWN";
  if (cardType == CARD_MMC) {
    typeName = "MMC";
  } else if (cardType == CARD_SD) {
    typeName = "SDSC";
  } else if (cardType == CARD_SDHC) {
    typeName = "SDHC";
  } else if (cardType == CARD_NONE) {
    Serial.println(F("No card detected."));
    return false;
  }
  Serial.printf("SD: %s, %llu MB\n", typeName,
                static_cast<unsigned long long>(SD.cardSize() / (1024ULL * 1024ULL)));
  return true;
}

bool nextFreePath(char* path, size_t pathSize) {
  for (; gNextFile < 1000; ++gNextFile) {
    snprintf(path, pathSize, "/capture_%03u.jpg", gNextFile);
    if (!SD.exists(path)) {
      return true;
    }
  }
  return false;
}

void capture() {
  if (!gSdReady || !gCameraReady) {
    Serial.println(F("not ready (camera or SD failed at boot)"));
    return;
  }

  camera_fb_t* fb = esp_camera_fb_get();
  if (fb == nullptr) {
    Serial.println(F("capture failed: esp_camera_fb_get() returned null"));
    return;
  }

  char path[32];
  if (!nextFreePath(path, sizeof(path))) {
    Serial.println(F("no free filename left"));
    esp_camera_fb_return(fb);
    return;
  }

  File file = SD.open(path, FILE_WRITE);
  if (!file) {
    Serial.printf("could not open %s for writing\n", path);
    esp_camera_fb_return(fb);
    return;
  }

  const size_t written = file.write(fb->buf, fb->len);
  file.close();

  Serial.printf("%s: %u bytes, %ux%u, wrote %u\n", path,
                static_cast<unsigned>(fb->len),
                static_cast<unsigned>(fb->width),
                static_cast<unsigned>(fb->height),
                static_cast<unsigned>(written));
  if (written != fb->len) {
    Serial.println(F("WARNING: short write; the card may be full or failing."));
  }

  ++gNextFile;
  esp_camera_fb_return(fb);
}

void listRoot() {
  File root = SD.open("/");
  if (!root) {
    return;
  }
  Serial.println(F("card root:"));
  File entry = root.openNextFile();
  while (entry) {
    Serial.printf("  %s (%u bytes)\n", entry.name(),
                  static_cast<unsigned>(entry.size()));
    entry = root.openNextFile();
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println(F("=== Quest Camera / camera + SD bring-up ==="));
  Serial.printf("PSRAM: %s (%lu bytes free)\n",
                psramFound() ? "found" : "NOT FOUND",
                static_cast<unsigned long>(ESP.getFreePsram()));

  if (!initSd()) {
    Serial.println(F("SD init failed; fix the card before testing the camera."));
    return;
  }
  gSdReady = true;
  listRoot();

  if (!initCamera()) {
    Serial.println(F("Camera init failed; SD is fine."));
    Serial.println(F("Reseat the camera FPC cable in the white connector and close the latch."));
    return;
  }
  gCameraReady = true;

  // The first frame after init is sometimes dark/green; throw one away.
  camera_fb_t* warmup = esp_camera_fb_get();
  if (warmup != nullptr) {
    esp_camera_fb_return(warmup);
  }

  Serial.println(F("Ready. Send 'c' or Enter to capture."));
  capture();
  listRoot();
}

void loop() {
  if (Serial.available() > 0) {
    const int c = Serial.read();
    while (Serial.available() > 0) {
      Serial.read();  // swallow CR/LF after the command
    }
    if (c == 'c' || c == 'C' || c == '\r' || c == '\n') {
      capture();
    }
  }
  delay(10);
}
