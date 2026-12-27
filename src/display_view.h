#pragma once

#include "quest_store.h"

// OLED address and pins match PLAN hardware map (XIAO D4/D5 = GPIO5/6).
static constexpr uint8_t kOledAddress = 0x3C;
static constexpr int kOledWidth = 128;
static constexpr int kOledHeight = 64;

class DisplayView {
 public:
  // Tries I2C OLED; on failure falls back to Serial-only "mock" display.
  bool begin();

  bool hasHardware() const { return hasHardware_; }

  void showQuest(const Quest& quest);
  // Free-shoot screen: no prompt, and how to get back to the quest.
  void showFree();
  void showStatus(const char* line1, const char* line2 = nullptr);
  // Renders `payload` as a dark-on-light QR on a white screen. With a caption,
  // the code shares the screen with wrapped caption lines (newlines allowed).
  // Returns false when the payload cannot be encoded at the display's version
  // limit (URL payloads fit version 2).
  bool showQr(const char* payload, const char* caption = nullptr);
  void clear();
  void sleep();
  void wake();

 private:
  bool hasHardware_ = false;

  void paintWrapped(const char* title, const char* body);
  void logLines(const char* title, const char* body);
};
