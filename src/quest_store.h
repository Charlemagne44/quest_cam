#pragma once

#include <stddef.h>
#include <stdint.h>

// Optional seasonal lean. `Any` means the prompt is valid year-round; the
// other values only make the prompt more likely to appear in that season.
enum class QuestBias : uint8_t {
  Any = 0,
  Spring,
  Summer,
  Autumn,
  Winter,
};

enum class Hemisphere : uint8_t {
  North = 0,
  South,
};

struct Quest {
  const char* id;
  const char* prompt;
  QuestBias bias;
};

class QuestStore {
 public:
  QuestStore() = default;
  ~QuestStore();

  QuestStore(const QuestStore&) = delete;
  QuestStore& operator=(const QuestStore&) = delete;

  // Loads the compile-in bank. Returns false only if the bank is empty.
  bool begin();

  // Optional: parse a JSON array of {id, prompt, bias?} into an override bank.
  // On failure the embedded bank remains active.
  bool loadFromJson(const char* json, size_t length);

  size_t count() const;
  const Quest& questAt(size_t index) const;

  // Legacy day-of-year rotation. Kept for callers that only have a day-of-year
  // (and for the existing tests); AppState uses questForDate() instead.
  const Quest& questForDay(uint16_t dayOfYear) const;

  // Deterministic, season-aware quest for a calendar date. Builds the yearly
  // plan lazily and falls back to modulo indexing if it cannot be allocated.
  const Quest& questForDate(uint16_t year, uint8_t month, uint8_t day);

  // Changes which season labels the calendar ranges map to. The plan is rebuilt
  // on the next questForDate() call.
  void setHemisphere(Hemisphere hemisphere);
  Hemisphere hemisphere() const { return hemisphere_; }

 private:
  const Quest* bank_ = nullptr;
  size_t count_ = 0;
  uint32_t fingerprint_ = 0;

  // Durable copies of the id/prompt strings; quests point into this buffer.
  char* jsonStorage_ = nullptr;
  Quest* jsonQuests_ = nullptr;
  size_t jsonCount_ = 0;

  // Lazy 365/366-day plan of bank indices.
  uint16_t* plan_ = nullptr;
  uint16_t planDays_ = 0;
  uint16_t planSeasonYear_ = 0;
  uint32_t planFingerprint_ = 0;
  Hemisphere hemisphere_ = Hemisphere::North;
  Hemisphere planHemisphere_ = Hemisphere::North;
  bool planValid_ = false;

  void clearJsonBank();
  void invalidatePlan();
  bool buildPlan(uint16_t seasonYear);
  uint32_t computeFingerprint() const;
};
