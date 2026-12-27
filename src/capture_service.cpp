#include "capture_service.h"

#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include <stdio.h>

#include "capture_naming.h"
#include "jpeg_exif.h"
#include "esp_camera.h"
#include "esp_timer.h"

namespace {

constexpr const char* kNamespace = "qc_cap";
constexpr const char* kSequenceKey = "cap_seq";
constexpr const char* kCaptureDir = "/captures";

// Camera pins: XIAO ESP32S3 Sense (same map as Seeed's camera_pins.h).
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

constexpr int kCameraPins[] = {
    kXclkPin, kSiodPin, kSiocPin, kY9Pin, kY8Pin,   kY7Pin,  kY6Pin,
    kY5Pin,   kY4Pin,   kY3Pin,   kY2Pin, kVsyncPin, kHrefPin, kPclkPin,
};

// microSD on the Sense expansion board (SPI).
constexpr int kSdCsPin = 21;
constexpr int kSdSckPin = 7;   // D8
constexpr int kSdMisoPin = 8;  // D9
constexpr int kSdMosiPin = 9;  // D10
constexpr int kSdPins[] = {kSdSckPin, kSdMisoPin, kSdMosiPin, kSdCsPin};
// Try fast first, fall back until the card answers. Long breadboard jumpers
// usually cap out around 10-20 MHz; the soldered harness should hold 40.
constexpr uint32_t kSdFrequencies[] = {40000000, 20000000, 10000000, 4000000};
constexpr size_t kSdFrequencyCount =
    sizeof(kSdFrequencies) / sizeof(kSdFrequencies[0]);
constexpr int kJpegQuality = 12;  // 0..63, lower is better/larger
// Discard frames after sensor startup until both a minimum frame count and
// minimum elapsed time pass so OV2640 AEC/AWB settle before saving a shot.
// Cap total wait so a stalled sensor cannot hang forever.
constexpr int kWarmupMinFrames = 10;
constexpr uint32_t kWarmupMinMs = 800;
constexpr uint32_t kWarmupMaxMs = 2500;
// EXIF Orientation tag written into every JPEG; 1 = normal, so no tag is
// written. Only needed for a 90 degree correction, which the sensor cannot do.
constexpr uint8_t kCaptureOrientation = 1;
// Sensor orientation applied at boot: bit 0 = vflip, bit 1 = hmirror (0-3).
// 2 = hmirror only. The previous camera used 1 (vflip only); the replacement
// module reads out 180 degrees from that, so both bits are toggled.
constexpr uint8_t kSensorOrientation = 2;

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

bool ensureCaptureDir() {
  if (SD.exists(kCaptureDir)) {
    return true;
  }
  if (!SD.mkdir(kCaptureDir)) {
    Serial.printf("CaptureService: could not create %s\n", kCaptureDir);
    return false;
  }
  Serial.printf("CaptureService: created %s\n", kCaptureDir);
  return true;
}

}  // namespace

bool CaptureService::initSd() {
  SPI.begin(kSdSckPin, kSdMisoPin, kSdMosiPin, kSdCsPin);

  bool mounted = false;
  uint32_t mountedFrequency = 0;
  for (size_t i = 0; i < kSdFrequencyCount; ++i) {
    const uint32_t frequency = kSdFrequencies[i];
    if (SD.begin(kSdCsPin, SPI, frequency)) {
      mounted = true;
      mountedFrequency = frequency;
      break;
    }
    Serial.printf("CaptureService: SD.begin failed at %lu Hz\n",
                  static_cast<unsigned long>(frequency));
    SD.end();
  }
  if (!mounted) {
    Serial.println(F("CaptureService: SD.begin failed at every clock"));
    SPI.end();
    return false;
  }
  Serial.printf("CaptureService: SD mounted at %lu Hz\n",
                static_cast<unsigned long>(mountedFrequency));

  const uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    Serial.println(F("CaptureService: no SD card detected"));
    SD.end();
    SPI.end();
    return false;
  }

  const char* typeName = "UNKNOWN";
  if (cardType == CARD_MMC) {
    typeName = "MMC";
  } else if (cardType == CARD_SD) {
    typeName = "SDSC";
  } else if (cardType == CARD_SDHC) {
    typeName = "SDHC";
  }
  Serial.printf("CaptureService: SD %s, %llu MB\n", typeName,
                static_cast<unsigned long long>(SD.cardSize() /
                                                (1024ULL * 1024ULL)));
  if (!ensureCaptureDir()) {
    SD.end();
    SPI.end();
    return false;
  }
  return true;
}

bool CaptureService::startCamera() {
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
  config.sccb_i2c_port = -1;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_VGA;  // 640x480
    config.fb_location = CAMERA_FB_IN_PSRAM;
    // Two buffers in LATEST mode keep the queue filled with the newest frames,
    // so esp_camera_fb_get() returns what the lens sees now. With one buffer in
    // WHEN_EMPTY mode the driver parks a frame in the buffer right after the
    // previous shot and hands that stale frame out on the next press.
    config.fb_count = 2;
    config.grab_mode = CAMERA_GRAB_LATEST;
  } else {
    Serial.println(F("CaptureService: WARNING no PSRAM; using QVGA in DRAM"));
    config.frame_size = FRAMESIZE_QVGA;  // 320x240
    config.fb_location = CAMERA_FB_IN_DRAM;
    config.fb_count = 1;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  }

  const esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("CaptureService: esp_camera_init failed 0x%04X (%s)\n", err,
                  cameraErrorName(err));
    return false;
  }

  sensor_t* sensor = esp_camera_sensor_get();
  if (sensor != nullptr) {
    Serial.printf("CaptureService: camera PID 0x%02X, VER 0x%02X\n",
                  sensor->id.PID, sensor->id.VER);
  }
  if (!applyOrientation(orientation_)) {
    Serial.println(F("CaptureService: could not apply sensor orientation"));
  }
  return true;
}

void CaptureService::beginWarmup() {
  if (cameraReady_ || cameraInitFailed_ || warming_) {
    return;
  }
  if (!startCamera()) {
    cameraInitFailed_ = true;
    return;
  }
  warming_ = true;
  warmupStartMs_ = millis();
  warmupFrames_ = 0;
  Serial.println(F("CaptureService: camera warming up"));
}

bool CaptureService::finishWarmup() {
  if (cameraReady_) {
    return true;
  }
  if (!warming_) {
    return false;
  }

  const uint32_t elapsedMs = millis() - warmupStartMs_;
  const bool settled =
      warmupFrames_ >= kWarmupMinFrames && elapsedMs >= kWarmupMinMs;
  if (!settled && elapsedMs < kWarmupMaxMs) {
    camera_fb_t* warmup = esp_camera_fb_get();
    if (warmup != nullptr) {
      esp_camera_fb_return(warmup);
      ++warmupFrames_;
    }
    const uint32_t elapsedNow = millis() - warmupStartMs_;
    if ((warmupFrames_ < kWarmupMinFrames || elapsedNow < kWarmupMinMs) &&
        elapsedNow < kWarmupMaxMs) {
      return false;
    }
  }

  warming_ = false;
  cameraReady_ = true;
  Serial.printf("CaptureService: camera warmed up (%d frames, %lu ms)\n",
                warmupFrames_,
                static_cast<unsigned long>(millis() - warmupStartMs_));
  return true;
}

bool CaptureService::pumpWarmup() {
  if (cameraReady_) {
    return true;
  }
  if (cameraInitFailed_) {
    return false;
  }
  if (!warming_) {
    beginWarmup();
  }
  return finishWarmup();
}

bool CaptureService::applyOrientation(uint8_t mode) {
  sensor_t* sensor = esp_camera_sensor_get();
  if (sensor == nullptr) {
    Serial.println(F("CaptureService: no sensor; orientation not applied"));
    return false;
  }
  sensor->set_vflip(sensor, mode & 1);
  sensor->set_hmirror(sensor, (mode >> 1) & 1);
  orientation_ = mode;
  Serial.printf("CaptureService: orientation %u (vflip=%u, hmirror=%u)\n",
                static_cast<unsigned>(mode), static_cast<unsigned>(mode & 1),
                static_cast<unsigned>((mode >> 1) & 1));
  return true;
}

bool CaptureService::setOrientation(uint8_t mode) {
  if (mode > 3) {
    Serial.printf("CaptureService: invalid orientation %u (use 0-3)\n",
                  static_cast<unsigned>(mode));
    return false;
  }
  orientation_ = mode;
  if (!ensureCameraReady()) {
    return false;
  }
  return applyOrientation(mode);
}

const char* CaptureService::cameraStateName() const {
  if (cameraReady_) {
    return "OK";
  }
  if (warming_) {
    return "warming";
  }
  return cameraInitFailed_ ? "FAIL" : "standby";
}

void CaptureService::beginStorage(MetaWriter* metaWriter) {
  meta_ = metaWriter;
  orientation_ = kSensorOrientation;
  cameraReady_ = false;
  cameraInitFailed_ = false;
  prefsReady_ = prefs_.begin(kNamespace, false);
  const uint32_t lastSequence =
      prefsReady_ ? prefs_.getUInt(kSequenceKey, 0) : 0;
  nextSequence_ = lastSequence + 1;
  if (nextSequence_ == 0) {
    nextSequence_ = 1;  // uint32_t wrap, practically unreachable
  }
  if (prefsReady_) {
    Serial.printf("CaptureService: resuming at sequence %lu\n",
                  static_cast<unsigned long>(nextSequence_));
  } else {
    Serial.println(
        F("CaptureService: NVS unavailable — sequence resets each boot"));
  }

  warming_ = false;
  warmupStartMs_ = 0;
  warmupFrames_ = 0;
  sdReady_ = initSd();
  Serial.printf("CaptureService: camera %s, SD %s\n", cameraStateName(),
                sdReady_ ? "OK" : "FAIL");
}

bool CaptureService::ensureSdReady() {
  if (sdReady_) {
    return true;
  }
  Serial.println(F("CaptureService: retrying SD mount"));
  sdReady_ = initSd();
  return sdReady_;
}

bool CaptureService::ensureCameraReady() {
  if (cameraReady_) {
    return true;
  }
  if (cameraInitFailed_) {
    return false;
  }
  beginWarmup();
  while (warming_) {
    if (!finishWarmup()) {
      delay(10);
    }
  }
  return cameraReady_;
}

void CaptureService::endCamera() {
  if (!cameraReady_ && !warming_) {
    return;
  }
  sensor_t* sensor = esp_camera_sensor_get();
  if (sensor != nullptr && sensor->set_reg != nullptr) {
    // The Sense ships an OV2640, but units with a swapped-in camera (the
    // replacement module) are OV3660. Their standby registers differ, and the
    // OV2640 sequence is a no-op on the OV3660, which then keeps drawing ~60 mA
    // on the always-on 3V3 rail through deep sleep.
    if (sensor->id.PID == OV3660_PID) {
      // OV3660: 0x3008 bit 6 = software power down.
      sensor->set_reg(sensor, 0x3008, 0x40, 0x40);
      Serial.println(F("CaptureService: OV3660 soft standby"));
    } else {
      // OV2640 bank 0x01, COM2 (0x09) bit 4 = soft sleep mode.
      sensor->set_reg(sensor, 0xFF, 0xFF, 0x01);
      sensor->set_reg(sensor, 0x09, 0x10, 0x10);
      Serial.println(F("CaptureService: OV2640 soft standby"));
    }
  }
  esp_camera_deinit();
  for (int pin : kCameraPins) {
    pinMode(pin, INPUT);
  }
  cameraReady_ = false;
  warming_ = false;
  Serial.println(F("CaptureService: camera in standby"));
}

void CaptureService::endStorage() {
  if (!sdReady_) {
    return;
  }
  SD.end();
  SPI.end();
  for (int pin : kSdPins) {
    pinMode(pin, INPUT);
  }
  sdReady_ = false;
}

void CaptureService::shutdown() {
  endCamera();
  endStorage();
}

CaptureResult CaptureService::capture(const Quest& quest,
                                      const char* capturedAtIso,
                                      const char* timeSource) {
  const int64_t startUs = esp_timer_get_time();

  CaptureResult result;
  result.ok = false;
  result.bytes = 0;
  result.jpgPath[0] = '\0';
  result.metaPath[0] = '\0';

  if (!ensureSdReady()) {
    Serial.printf("CaptureService: not ready (camera %s, SD FAIL)\n",
                  cameraStateName());
    return result;
  }
  if (!ensureCameraReady()) {
    Serial.println(F("CaptureService: camera init failed"));
    return result;
  }
  if (meta_ == nullptr) {
    Serial.println(F("CaptureService: no MetaWriter"));
    return result;
  }
  if (!ensureCaptureDir()) {
    endStorage();
    return result;
  }

  // Reserve the sequence, but skip stems that already exist on the card (for
  // example after an NVS erase or a card from another unit).
  uint32_t sequence = nextSequence_;
  questcam::buildCapturePaths(capturedAtIso, sequence, result.jpgPath,
                              sizeof(result.jpgPath), result.metaPath,
                              sizeof(result.metaPath));
  uint32_t guard = 0;
  while (SD.exists(result.jpgPath) && guard++ < 1000) {
    ++sequence;
    questcam::buildCapturePaths(capturedAtIso, sequence, result.jpgPath,
                                sizeof(result.jpgPath), result.metaPath,
                                sizeof(result.metaPath));
  }
  if (guard >= 1000) {
    Serial.println(F("CaptureService: no free capture stem after 1000 tries"));
    return result;
  }
  nextSequence_ = sequence + 1;
  if (prefsReady_) {
    prefs_.putUInt(kSequenceKey, sequence);
  }

  const int64_t grabStartUs = esp_timer_get_time();
  camera_fb_t* fb = esp_camera_fb_get();
  const int64_t grabbedUs = esp_timer_get_time();
  if (fb == nullptr) {
    Serial.println(F("CaptureService: esp_camera_fb_get() returned null"));
    return result;
  }
  // How old the frame already was when we got it (the driver stamps frames in
  // esp_timer microseconds since boot). Large values mean a stale frame.
  const int64_t frameStampUs =
      static_cast<int64_t>(fb->timestamp.tv_sec) * 1000000LL +
      fb->timestamp.tv_usec;
  const long frameAgeMs = static_cast<long>((grabbedUs - frameStampUs) / 1000);

  File file = SD.open(result.jpgPath, FILE_WRITE);
  if (!file) {
    Serial.printf("CaptureService: could not open %s\n", result.jpgPath);
    esp_camera_fb_return(fb);
    endStorage();
    return result;
  }

  const size_t length = fb->len;
  const uint16_t width = fb->width;
  const uint16_t height = fb->height;

  // Splice an EXIF Orientation segment in right after SOI (FF D8) when a
  // non-default tag is configured. Falls back to the raw frame if SOI is
  // missing.
  uint8_t exif[questcam::kExifOrientationSegmentBytes];
  const bool hasSoi = length >= 2 && fb->buf[0] == 0xFF && fb->buf[1] == 0xD8;
  const bool tagOrientation = hasSoi && kCaptureOrientation != 1;
  const size_t exifBytes =
      tagOrientation ? questcam::buildExifOrientationSegment(
                           kCaptureOrientation, exif, sizeof(exif))
                     : 0;
  const size_t total = length + exifBytes;
  size_t written = 0;
  if (tagOrientation) {
    written = file.write(fb->buf, 2);
    written += file.write(exif, exifBytes);
    written += file.write(fb->buf + 2, length - 2);
  } else {
    written = file.write(fb->buf, length);
  }
  file.close();
  esp_camera_fb_return(fb);

  if (written != total) {
    Serial.printf("CaptureService: short JPEG write (%u of %u); removing %s\n",
                  static_cast<unsigned>(written), static_cast<unsigned>(total),
                  result.jpgPath);
    SD.remove(result.jpgPath);
    return result;
  }

  CaptureMeta meta;
  meta.questId = quest.id;
  meta.prompt = quest.prompt;
  meta.capturedAt = capturedAtIso;
  meta.image = result.jpgPath;
  meta.timeSource = timeSource;
  meta.bytes = static_cast<uint32_t>(total);
  meta.synced = false;

  const bool metaOk = meta_->writeToFile(meta, result.metaPath);
  result.ok = metaOk;
  result.bytes = static_cast<uint32_t>(total);
  if (!metaOk) {
    Serial.printf(
        "CaptureService: JPEG saved but sidecar failed (%s); JPEG kept\n",
        result.metaPath);
    return result;
  }

  Serial.printf(
      "CaptureService: timing prep %ld ms, grab %ld ms (frame age %ld ms), "
      "total %ld ms\n",
      static_cast<long>((grabStartUs - startUs) / 1000),
      static_cast<long>((grabbedUs - grabStartUs) / 1000), frameAgeMs,
      static_cast<long>((esp_timer_get_time() - startUs) / 1000));
  Serial.printf("CaptureService: saved %s (%u bytes, %ux%u) + %s\n",
                result.jpgPath, static_cast<unsigned>(total), width, height,
                result.metaPath);
  return result;
}
