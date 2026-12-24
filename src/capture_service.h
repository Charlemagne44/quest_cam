#pragma once

#include <Preferences.h>

#include "meta_writer.h"
#include "quest_store.h"

struct CaptureResult {
  bool ok;
  uint32_t bytes;
  char jpgPath[64];
  char metaPath[64];
};

class CaptureService {
 public:
  // Mounts microSD and loads the persisted capture sequence without powering up
  // the OV2640 sensor. Call beginWarmup() after the quest is on screen so the
  // first shutter press does not wait on AEC/AWB settle.
  void beginStorage(MetaWriter* metaWriter);

  // Mounts microSD on demand if it was unavailable at boot or after an error.
  bool ensureSdReady();

  // Powers up the OV2640 and starts discarding frames for AEC/AWB settle.
  // Safe to call more than once; no-ops if already warming, ready, or failed.
  void beginWarmup();

  // Advances an in-progress warmup by one frame. Call from the main loop so
  // shutter polling stays live. Returns true once the camera is ready.
  bool pumpWarmup();

  // Initializes the OV2640 sensor if needed and blocks until warmup finishes.
  bool ensureCameraReady();

  // Puts the OV2640 into software standby, stops XCLK, deinitializes the
  // driver, and sets camera GPIOs to INPUT.
  void endCamera();

  // Unmounts microSD and shuts down SPI.
  void endStorage();

  // Tears down both camera and microSD before entering deep sleep.
  void shutdown();

  // Captures a JPEG to /captures and writes the paired sidecar JSON.
  CaptureResult capture(const Quest& quest, const char* capturedAtIso,
                        const char* timeSource);

  bool cameraReady() const { return cameraReady_; }
  bool cameraWarming() const { return warming_; }
  // True while active, warming, or in standby; false only after an init failure.
  bool cameraAvailable() const { return !cameraInitFailed_; }
  const char* cameraStateName() const;
  bool sdReady() const { return sdReady_; }

  // Sets the sensor orientation live. Bit 0 = vflip, bit 1 = hmirror (0-3).
  // Returns false if the camera fails to initialize or the mode is out of range.
  bool setOrientation(uint8_t mode);
  uint8_t orientation() const { return orientation_; }

 private:
  bool initSd();
  bool startCamera();
  bool finishWarmup();
  bool applyOrientation(uint8_t mode);

  MetaWriter* meta_ = nullptr;
  Preferences prefs_;
  bool prefsReady_ = false;
  bool sdReady_ = false;
  bool cameraReady_ = false;
  bool cameraInitFailed_ = false;
  bool warming_ = false;
  uint32_t warmupStartMs_ = 0;
  int warmupFrames_ = 0;
  uint32_t nextSequence_ = 1;
  uint8_t orientation_ = 2;
};
