#pragma once

#include <Preferences.h>

#include "capture_service.h"
#include "clock.h"
#include "display_view.h"
#include "quest_store.h"

class CaptureIndexStore;

enum class AppPhase {
  ShowQuest,
  Ready,
  Capturing,
  Saved,
  Status,  // transient message (network, delete, error) over the quest view
  Updating,  // OTA check/apply — do not auto-clear or sleep
};

// What a shutter press records. Quest: today's prompt tags every photo, with
// unlimited retakes. Free: photos carry no quest tag. Free shoot is scoped to
// one local day: it lapses at local midnight, or sooner when toggled off.
enum class CaptureMode : uint8_t {
  Quest = 0,
  Free = 1,
};

class AppState {
 public:
  void begin(QuestStore* quests, DisplayView* display, CaptureService* capture,
             QuestClock* clock, CaptureIndexStore* index);

  AppPhase phase() const { return phase_; }

  // Virtual calendar for quest-of-day. Invalid dates are ignored.
  void setDate(uint16_t year, uint8_t month, uint8_t day);
  uint16_t dayOfYear() const;

  void refreshQuest();
  void onShutter();
  void tick();  // restores the quest view after Saved/Status

  // Shows a two-line message for holdMs, then returns to the quest.
  void notify(const char* line1, const char* line2, uint32_t holdMs);

  // Shows a connection QR (optionally with caption text) for holdMs, then
  // returns to the quest. Ignored while capturing or updating.
  bool notifyQr(const char* payload, const char* caption, uint32_t holdMs);

  // Holds the OLED on an OTA screen until endUpdating() or a later notify.
  void beginUpdating();
  void endUpdating();

  // True while capture or OTA should block idle deep sleep.
  bool busy() const;

  CaptureMode mode() const { return mode_; }
  static const char* modeName(CaptureMode mode);

  // Switches mode and persists it (free shoot is remembered for the current
  // local day). Refused while a capture is in flight.
  bool setMode(CaptureMode mode);
  void toggleMode();

  // The quest that tags captures: today's quest in Quest mode, an empty quest
  // in Free mode.
  const Quest& currentQuest() const { return current_; }

  // Today's prompt, whatever the mode. The web UI shows it so a free-shoot day
  // still has a way back.
  const Quest& todaysQuest() const { return today_; }

 private:
  QuestStore* quests_ = nullptr;
  DisplayView* display_ = nullptr;
  CaptureService* capture_ = nullptr;
  QuestClock* clock_ = nullptr;
  CaptureIndexStore* index_ = nullptr;
  Preferences prefs_;
  bool prefsReady_ = false;

  AppPhase phase_ = AppPhase::ShowQuest;
  CaptureMode mode_ = CaptureMode::Quest;
  Quest current_{"", "", QuestBias::Any};
  Quest today_{"", "", QuestBias::Any};
  // Local date (YYYYMMDD) on which free shoot was last switched on, or 0. The
  // mode is Free only while this equals today's local date, so it expires at
  // local midnight with no timer and survives reboot or deep sleep.
  uint32_t freeDay_ = 0;
  uint32_t savedAtMs_ = 0;
  uint32_t noticeAtMs_ = 0;
  uint32_t noticeHoldMs_ = 0;

  uint32_t localDateKey() const;
  bool updateQuestForToday();
  void enterShowQuest();
};
