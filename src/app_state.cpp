#include "app_state.h"

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "capture_index_store.h"

namespace {
constexpr uint32_t kSavedHoldMs = 2000;
constexpr uint32_t kDefaultNoticeMs = 2500;
constexpr const char* kPrefsNamespace = "qc_app";
constexpr const char* kFreeDayKey = "free_day";
const Quest kNoQuest = {"", "", QuestBias::Any};
}  // namespace

void AppState::begin(QuestStore* quests, DisplayView* display,
                     CaptureService* capture, QuestClock* clock,
                     CaptureIndexStore* index) {
  quests_ = quests;
  display_ = display;
  capture_ = capture;
  clock_ = clock;
  index_ = index;
  prefsReady_ = prefs_.begin(kPrefsNamespace, false);
  freeDay_ = prefsReady_ ? prefs_.getUInt(kFreeDayKey, 0) : 0;
  phase_ = AppPhase::ShowQuest;
  enterShowQuest();
}

const char* AppState::modeName(CaptureMode mode) {
  return mode == CaptureMode::Free ? "free" : "quest";
}

uint32_t AppState::localDateKey() const {
  // Same 2026-01-01 default as enterShowQuest() when there is no clock.
  const uint32_t year = clock_ != nullptr ? clock_->year() : 2026;
  const uint32_t month = clock_ != nullptr ? clock_->month() : 1;
  const uint32_t day = clock_ != nullptr ? clock_->day() : 1;
  return year * 10000UL + month * 100UL + day;
}

bool AppState::setMode(CaptureMode mode) {
  if (phase_ == AppPhase::Capturing || phase_ == AppPhase::Updating) {
    return false;  // never switch mid-capture or mid-OTA
  }
  const uint32_t wanted = mode == CaptureMode::Free ? localDateKey() : 0;
  if (wanted != freeDay_) {
    freeDay_ = wanted;
    if (prefsReady_) {
      prefs_.putUInt(kFreeDayKey, freeDay_);
    }
  }
  enterShowQuest();
  return true;
}

void AppState::toggleMode() {
  setMode(mode_ == CaptureMode::Free ? CaptureMode::Quest : CaptureMode::Free);
}

void AppState::setDate(uint16_t year, uint8_t month, uint8_t day) {
  if (clock_ != nullptr) {
    if (!clock_->setDate(year, month, day)) {
      Serial.printf("AppState: ignoring invalid date %04u-%02u-%02u\n", year,
                    month, day);
      return;
    }
  }
  Serial.printf("AppState: date set %04u-%02u-%02u (doy %u)\n", year, month,
                day, dayOfYear());
  refreshQuest();
}

uint16_t AppState::dayOfYear() const {
  return clock_ != nullptr ? clock_->dayOfYear() : 1;
}

void AppState::refreshQuest() {
  if (phase_ == AppPhase::Ready || phase_ == AppPhase::ShowQuest) {
    enterShowQuest();
    return;
  }
  // Keep today's prompt/mode current without overwriting an active transient
  // screen (e.g. "Wi-Fi connected" or "Saved"); tick() redraws when it expires.
  updateQuestForToday();
}

bool AppState::updateQuestForToday() {
  if (quests_ == nullptr) {
    return false;
  }
  // Use the real calendar date so the season-year plan can pick the prompt.
  // Without a clock (host tests, partial bring-up) fall back to the same
  // 2026-01-01 default the virtual clock uses.
  const uint16_t year = clock_ != nullptr ? clock_->year() : 2026;
  const uint8_t month = clock_ != nullptr ? clock_->month() : 1;
  const uint8_t day = clock_ != nullptr ? clock_->day() : 1;
  today_ = quests_->questForDate(year, month, day);

  // Free shoot only counts on the local day it was switched on; any later date
  // (clock rollover, time zone change, NTP correction) drops back to the quest.
  mode_ = (freeDay_ != 0 && freeDay_ == localDateKey()) ? CaptureMode::Free
                                                        : CaptureMode::Quest;
  current_ = mode_ == CaptureMode::Free ? kNoQuest : today_;
  return true;
}

void AppState::enterShowQuest() {
  if (!updateQuestForToday()) {
    return;
  }

  phase_ = AppPhase::ShowQuest;
  if (display_) {
    if (mode_ == CaptureMode::Free) {
      display_->showFree();
    } else {
      display_->showQuest(today_);
    }
  }
  phase_ = AppPhase::Ready;
  if (mode_ == CaptureMode::Free) {
    Serial.printf("AppState: Ready — free shoot (today's quest %s)\n",
                  today_.id);
  } else {
    Serial.printf("AppState: Ready — %s: %s\n", today_.id, today_.prompt);
  }
}

void AppState::notify(const char* line1, const char* line2, uint32_t holdMs) {
  if (phase_ == AppPhase::Capturing || phase_ == AppPhase::Updating) {
    return;  // never interrupt a capture or OTA transfer
  }
  if (display_) {
    display_->showStatus(line1, line2);
  }
  phase_ = AppPhase::Status;
  noticeAtMs_ = millis();
  noticeHoldMs_ = holdMs == 0 ? kDefaultNoticeMs : holdMs;
}

bool AppState::notifyQr(const char* payload, const char* caption,
                        uint32_t holdMs) {
  if (phase_ == AppPhase::Capturing || phase_ == AppPhase::Updating) {
    return false;  // never interrupt a capture or OTA transfer
  }
  if (payload == nullptr || payload[0] == '\0') {
    return false;
  }
  if (display_ != nullptr && !display_->showQr(payload, caption)) {
    return false;
  }
  phase_ = AppPhase::Status;
  noticeAtMs_ = millis();
  noticeHoldMs_ = holdMs == 0 ? kDefaultNoticeMs : holdMs;
  return true;
}

void AppState::beginUpdating() {
  phase_ = AppPhase::Updating;
}

void AppState::endUpdating() {
  if (phase_ == AppPhase::Updating) {
    enterShowQuest();
  }
}

bool AppState::busy() const {
  return phase_ == AppPhase::Capturing || phase_ == AppPhase::Saved ||
         phase_ == AppPhase::Updating;
}

void AppState::onShutter() {
  if (phase_ == AppPhase::Capturing || phase_ == AppPhase::Saved ||
      phase_ == AppPhase::Updating) {
    Serial.println("AppState: shutter ignored (busy)");
    return;
  }
  if (capture_ == nullptr || display_ == nullptr) {
    return;
  }

  phase_ = AppPhase::Capturing;
  const char* label =
      mode_ == CaptureMode::Free ? "Free shot" : current_.id;
  const bool coldCamera = !capture_->cameraReady();
  display_->showStatus(coldCamera ? "Warming up..." : "Capturing...", label);

  const bool hadSd = capture_->sdReady();
  if (!capture_->ensureSdReady()) {
    display_->showStatus("No SD card", "Insert & retry");
    phase_ = AppPhase::Ready;
    return;
  }
  if (!hadSd && index_ != nullptr && !index_->ready()) {
    index_->begin();
  }
  if (coldCamera) {
    if (!capture_->ensureCameraReady()) {
      Serial.println(F("AppState: camera init failed"));
      display_->showStatus("Capture failed", "Try again");
      phase_ = AppPhase::Ready;
      return;
    }
    display_->showStatus("Capturing...", label);
  }

  // Local time with offset, "2026-11-20T10:30:05-05:00" (25 chars + NUL).
  char capturedAt[32] = {0};
  if (clock_ == nullptr || clock_->nowIso(capturedAt, sizeof(capturedAt)) == 0) {
    snprintf(capturedAt, sizeof(capturedAt), "1970-01-01T00:00:00Z");
  }

  const CaptureResult result =
      capture_->capture(current_, capturedAt,
                        clock_ != nullptr ? clock_->timeSourceName() : "virtual");

  if (!result.ok) {
    if (!capture_->sdReady()) {
      display_->showStatus("No SD card", "Insert & retry");
    } else {
      display_->showStatus("Capture failed", "Try again");
    }
    phase_ = AppPhase::Ready;
    return;
  }

  if (index_ != nullptr) {
    questcam::CaptureIndexEntry entry;
    memset(&entry, 0, sizeof(entry));
    const char* base = strrchr(result.jpgPath, '/');
    base = base != nullptr ? base + 1 : result.jpgPath;
    snprintf(entry.id, sizeof(entry.id), "%s", base);
    char* dot = strrchr(entry.id, '.');
    if (dot != nullptr) {
      *dot = '\0';
    }
    snprintf(entry.questId, sizeof(entry.questId), "%s",
             current_.id != nullptr ? current_.id : "");
    snprintf(entry.prompt, sizeof(entry.prompt), "%s",
             current_.prompt != nullptr ? current_.prompt : "");
    snprintf(entry.capturedAt, sizeof(entry.capturedAt), "%s", capturedAt);
    snprintf(entry.timeSource, sizeof(entry.timeSource), "%s",
             clock_ != nullptr ? clock_->timeSourceName() : "virtual");
    entry.bytes = result.bytes;
    if (!index_->append(entry)) {
      Serial.println(F("AppState: capture saved but index append failed"));
    }
  }

  display_->showStatus("Saved", label);
  phase_ = AppPhase::Saved;
  savedAtMs_ = millis();
}

void AppState::tick() {
  if (phase_ == AppPhase::Updating) {
    return;
  }
  if (phase_ == AppPhase::Saved) {
    if (millis() - savedAtMs_ < kSavedHoldMs) {
      return;
    }
    enterShowQuest();
    return;
  }
  if (phase_ == AppPhase::Status) {
    if (millis() - noticeAtMs_ < noticeHoldMs_) {
      return;
    }
    enterShowQuest();
  }
}
