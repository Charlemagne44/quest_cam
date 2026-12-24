#include "quest_store.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <stdlib.h>
#include <string.h>

#include "gregorian.h"

namespace {

// Keep prompts short enough for 128x64 OLED word-wrap (a few lines).
const Quest kEmbeddedQuests[] = {
    {"q01", "Find a strong shadow", QuestBias::Any},
    {"q02", "Shoot something blue", QuestBias::Any},
    {"q03", "Frame a doorway", QuestBias::Any},
    {"q04", "Capture motion blur", QuestBias::Any},
    {"q05", "Close-up of texture", QuestBias::Any},
    {"q06", "Silhouette against light", QuestBias::Any},
    {"q07", "Three of a kind", QuestBias::Any},
    {"q08", "Reflection in water", QuestBias::Any},
    {"q09", "Something round", QuestBias::Any},
    {"q10", "Look up — sky or ceiling", QuestBias::Any},
    {"q11", "Hands at work", QuestBias::Any},
    {"q12", "A quiet corner", QuestBias::Any},
};

const size_t kEmbeddedCount =
    sizeof(kEmbeddedQuests) / sizeof(kEmbeddedQuests[0]);

// Longest meteorological season is 92 days (spring and summer).
constexpr size_t kMaxRunDays = 92;
constexpr size_t kMaxPlanDays = 366;
constexpr uint32_t kFnvOffset = 2166136261u;
constexpr uint32_t kFnvPrime = 16777619u;

bool equalsIgnoreCase(const char* a, const char* b) {
  if (a == nullptr || b == nullptr) {
    return false;
  }
  while (*a != '\0' && *b != '\0') {
    char ca = *a;
    char cb = *b;
    if (ca >= 'A' && ca <= 'Z') {
      ca = static_cast<char>(ca - 'A' + 'a');
    }
    if (cb >= 'A' && cb <= 'Z') {
      cb = static_cast<char>(cb - 'A' + 'a');
    }
    if (ca != cb) {
      return false;
    }
    ++a;
    ++b;
  }
  return *a == '\0' && *b == '\0';
}

QuestBias parseBias(const char* text) {
  if (equalsIgnoreCase(text, "spring")) {
    return QuestBias::Spring;
  }
  if (equalsIgnoreCase(text, "summer")) {
    return QuestBias::Summer;
  }
  if (equalsIgnoreCase(text, "autumn")) {
    return QuestBias::Autumn;
  }
  if (equalsIgnoreCase(text, "winter")) {
    return QuestBias::Winter;
  }
  return QuestBias::Any;
}

// SplitMix32 finalizer. Used to derive independent shuffle seeds from a small
// amount of stable input (season-year, bank fingerprint, hemisphere).
uint32_t splitmix32(uint32_t x) {
  x += 0x9E3779B9u;
  x = (x ^ (x >> 16)) * 0x21F0AAADu;
  x = (x ^ (x >> 15)) * 0x735A2D97u;
  return x ^ (x >> 15);
}

class XorShift32 {
 public:
  explicit XorShift32(uint32_t seed) : state_(seed == 0 ? 1u : seed) {}

  uint32_t next() {
    uint32_t x = state_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    state_ = x;
    return state_;
  }

 private:
  uint32_t state_;
};

void shuffle(uint16_t* values, size_t count, uint32_t seed) {
  XorShift32 rng(seed);
  for (size_t i = count; i > 1; --i) {
    const size_t j = static_cast<size_t>(rng.next() % i);
    const uint16_t tmp = values[i - 1];
    values[i - 1] = values[j];
    values[j] = tmp;
  }
}

bool contains(const uint16_t* values, size_t count, uint16_t value) {
  for (size_t i = 0; i < count; ++i) {
    if (values[i] == value) {
      return true;
    }
  }
  return false;
}

uint32_t hashText(uint32_t hash, const char* text) {
  if (text != nullptr) {
    while (*text != '\0') {
      hash ^= static_cast<uint8_t>(*text);
      hash *= kFnvPrime;
      ++text;
    }
  }
  // Field separator so ("ab", "c") and ("a", "bc") do not collide.
  hash ^= 0xFFu;
  hash *= kFnvPrime;
  return hash;
}

}  // namespace

QuestStore::~QuestStore() { clearJsonBank(); }

bool QuestStore::begin() {
  clearJsonBank();
  bank_ = kEmbeddedQuests;
  count_ = kEmbeddedCount;
  fingerprint_ = computeFingerprint();
  return count_ > 0;
}

void QuestStore::clearJsonBank() {
  free(jsonStorage_);
  free(jsonQuests_);
  jsonStorage_ = nullptr;
  jsonQuests_ = nullptr;
  jsonCount_ = 0;
  invalidatePlan();
}

void QuestStore::invalidatePlan() {
  free(plan_);
  plan_ = nullptr;
  planDays_ = 0;
  planSeasonYear_ = 0;
  planFingerprint_ = 0;
  planHemisphere_ = hemisphere_;
  planValid_ = false;
}

uint32_t QuestStore::computeFingerprint() const {
  uint32_t hash = kFnvOffset;
  for (size_t i = 0; i < count_; ++i) {
    hash = hashText(hash, bank_[i].id);
    hash = hashText(hash, bank_[i].prompt);
    hash ^= static_cast<uint8_t>(bank_[i].bias);
    hash *= kFnvPrime;
  }
  return hash;
}

bool QuestStore::loadFromJson(const char* json, size_t length) {
  if (json == nullptr || length == 0) {
    return false;
  }

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, json, length);
  if (err) {
    Serial.printf("QuestStore: JSON parse failed: %s\n", err.c_str());
    return false;
  }

  JsonArray arr = doc.as<JsonArray>();
  if (arr.isNull() || arr.size() == 0) {
    Serial.println("QuestStore: JSON is not a non-empty array");
    return false;
  }

  const size_t n = arr.size();
  Quest* quests = static_cast<Quest*>(calloc(n, sizeof(Quest)));
  if (quests == nullptr) {
    return false;
  }

  // Copy each string out of the transient JsonDocument. Pointers obtained from
  // `obj[...]` are only valid while `doc` is alive, so keeping them would dangle
  // as soon as this function returns.
  char* storage = static_cast<char*>(malloc(length + 1));
  if (storage == nullptr) {
    free(quests);
    return false;
  }

  size_t used = 0;
  size_t filled = 0;
  for (JsonObject obj : arr) {
    const char* id = obj["id"];
    const char* prompt = obj["prompt"];
    if (id == nullptr || prompt == nullptr) {
      continue;
    }

    const size_t idLen = strlen(id) + 1;
    const size_t promptLen = strlen(prompt) + 1;
    if (used + idLen + promptLen > length + 1) {
      continue;  // cannot happen for well-formed input; preserve the guard
    }

    memcpy(storage + used, id, idLen);
    quests[filled].id = storage + used;
    used += idLen;

    memcpy(storage + used, prompt, promptLen);
    quests[filled].prompt = storage + used;
    used += promptLen;

    const char* biasText = obj["bias"].as<const char*>();
    quests[filled].bias = parseBias(biasText);
    if (biasText != nullptr && quests[filled].bias == QuestBias::Any &&
        !equalsIgnoreCase(biasText, "any")) {
      Serial.printf("QuestStore: unknown bias '%s' for %s\n", biasText, id);
    }

    ++filled;
  }

  if (filled == 0) {
    free(quests);
    free(storage);
    return false;
  }

  clearJsonBank();
  jsonStorage_ = storage;
  jsonQuests_ = quests;
  jsonCount_ = filled;
  bank_ = jsonQuests_;
  count_ = jsonCount_;
  fingerprint_ = computeFingerprint();
  Serial.printf("QuestStore: loaded %u quests from JSON\n",
                static_cast<unsigned>(count_));
  return true;
}

size_t QuestStore::count() const { return count_; }

const Quest& QuestStore::questAt(size_t index) const {
  static const Quest kEmpty = {"", "", QuestBias::Any};
  if (count_ == 0) {
    return kEmpty;
  }
  return bank_[index % count_];
}

const Quest& QuestStore::questForDay(uint16_t dayOfYear) const {
  if (count_ == 0) {
    return questAt(0);
  }
  uint16_t doy = dayOfYear;
  if (doy == 0) {
    doy = 1;
  }
  return questAt(static_cast<size_t>((doy - 1) % count_));
}

const Quest& QuestStore::questForDate(uint16_t year, uint8_t month,
                                      uint8_t day) {
  if (count_ == 0 || !questcam::isValidDate(year, month, day)) {
    return questAt(0);
  }

  const uint16_t seasonYear = month >= 3 ? year : static_cast<uint16_t>(year - 1);
  const uint16_t dayIndex = questcam::seasonDayIndex(year, month, day);
  const uint16_t days = questcam::daysInSeasonYear(seasonYear);

  if (!planValid_ || planSeasonYear_ != seasonYear ||
      planFingerprint_ != fingerprint_ || planHemisphere_ != hemisphere_ ||
      planDays_ != days) {
    if (!buildPlan(seasonYear)) {
      return questAt(static_cast<size_t>(dayIndex) % count_);
    }
  }

  if (plan_ == nullptr || dayIndex >= planDays_) {
    return questAt(static_cast<size_t>(dayIndex) % count_);
  }
  return questAt(plan_[dayIndex]);
}

void QuestStore::setHemisphere(Hemisphere hemisphere) {
  if (hemisphere_ == hemisphere) {
    return;
  }
  hemisphere_ = hemisphere;
  invalidatePlan();
}

bool QuestStore::buildPlan(uint16_t seasonYear) {
  invalidatePlan();
  if (count_ == 0 || count_ > 0xFFFFu) {
    return false;
  }

  const uint16_t days = questcam::daysInSeasonYear(seasonYear);
  if (days == 0 || days > kMaxPlanDays) {
    return false;
  }

  uint16_t* plan = static_cast<uint16_t*>(malloc(days * sizeof(uint16_t)));
  if (plan == nullptr) {
    return false;
  }

  // One scratch block, partitioned per run:
  // [remaining][matching][neutral][others][cycle]
  const size_t n = count_;
  uint16_t* scratch =
      static_cast<uint16_t*>(malloc(n * 5 * sizeof(uint16_t)));
  if (scratch == nullptr) {
    free(plan);
    return false;
  }
  uint16_t* remaining = scratch;
  uint16_t* matching = scratch + n;
  uint16_t* neutral = scratch + 2 * n;
  uint16_t* others = scratch + 3 * n;
  uint16_t* cycle = scratch + 4 * n;

  for (size_t i = 0; i < n; ++i) {
    remaining[i] = static_cast<uint16_t>(i);
  }
  size_t remainingCount = n;

  const uint32_t baseSeed = splitmix32(
      static_cast<uint32_t>(seasonYear) ^ fingerprint_ ^
      (hemisphere_ == Hemisphere::South ? 0x85EBCA6Bu : 0u));
  shuffle(remaining, remainingCount, baseSeed);

  const QuestBias northLabels[4] = {QuestBias::Spring, QuestBias::Summer,
                                    QuestBias::Autumn, QuestBias::Winter};
  const QuestBias southLabels[4] = {QuestBias::Autumn, QuestBias::Winter,
                                    QuestBias::Spring, QuestBias::Summer};
  const QuestBias* labels =
      hemisphere_ == Hemisphere::South ? southLabels : northLabels;

  const uint16_t starts[4] = {0, 92, 184, 275};
  const uint16_t lengths[4] = {
      92, 92, 91, static_cast<uint16_t>(days - 275)};

  for (size_t run = 0; run < 4; ++run) {
    const uint16_t start = starts[run];
    const uint16_t length = lengths[run];
    if (length == 0 || length > kMaxRunDays ||
        static_cast<size_t>(start) + length > days) {
      free(scratch);
      free(plan);
      return false;
    }

    const QuestBias label = labels[run];
    const uint32_t runSeed =
        splitmix32(baseSeed ^ (static_cast<uint32_t>(run) * 0x9E3779B9u) ^
                   static_cast<uint32_t>(label));

    size_t matchingCount = 0;
    size_t neutralCount = 0;
    size_t otherCount = 0;
    for (size_t i = 0; i < remainingCount; ++i) {
      const uint16_t index = remaining[i];
      const QuestBias bias = bank_[index].bias;
      if (bias == label) {
        matching[matchingCount++] = index;
      } else if (bias == QuestBias::Any) {
        neutral[neutralCount++] = index;
      } else {
        others[otherCount++] = index;
      }
    }

    uint16_t picks[kMaxRunDays];
    size_t pickCount = 0;

    // 1. The season's own prompts, up to the number of days in the run.
    shuffle(matching, matchingCount, runSeed);
    for (size_t i = 0; i < matchingCount && pickCount < length; ++i) {
      picks[pickCount++] = matching[i];
    }

    // 2. Fill the rest from unbiased prompts so another season's leftovers do
    //    not crowd out this season's own set.
    if (pickCount < length) {
      shuffle(neutral, neutralCount, splitmix32(runSeed ^ 0x11111111u));
      for (size_t i = 0; i < neutralCount && pickCount < length; ++i) {
        picks[pickCount++] = neutral[i];
      }
    }

    // 3. Only then let other seasons' prompts spill into this run.
    if (pickCount < length) {
      shuffle(others, otherCount, splitmix32(runSeed ^ 0x22222222u));
      for (size_t i = 0; i < otherCount && pickCount < length; ++i) {
        picks[pickCount++] = others[i];
      }
    }

    // 4. A bank smaller than the year repeats. Cycle leftovers first; if every
    //    remaining index is already picked, repeat the picks themselves.
    if (pickCount < length) {
      size_t cycleCount = 0;
      for (size_t i = 0; i < remainingCount; ++i) {
        if (!contains(picks, pickCount, remaining[i])) {
          cycle[cycleCount++] = remaining[i];
        }
      }
      shuffle(cycle, cycleCount, splitmix32(runSeed ^ 0x44444444u));
      size_t cursor = 0;
      while (pickCount < length && cycleCount > 0) {
        picks[pickCount++] = cycle[cursor % cycleCount];
        ++cursor;
      }
      // If every remaining index is already picked, cycle the picks
      // themselves. This is the embedded/small-bank path; it must not collapse
      // the whole run onto a single prompt.
      const size_t baseCount = pickCount;
      if (baseCount == 0) {
        while (pickCount < length) {
          picks[pickCount++] = 0;
        }
      } else {
        size_t repeat = 0;
        while (pickCount < length) {
          picks[pickCount++] = picks[repeat % baseCount];
          ++repeat;
        }
      }
    }

    shuffle(picks, length, splitmix32(runSeed ^ 0x33333333u));
    for (size_t i = 0; i < length; ++i) {
      plan[start + i] = picks[i];
    }

    size_t write = 0;
    for (size_t i = 0; i < remainingCount; ++i) {
      if (!contains(picks, length, remaining[i])) {
        remaining[write++] = remaining[i];
      }
    }
    remainingCount = write;
  }

  free(scratch);
  plan_ = plan;
  planDays_ = days;
  planSeasonYear_ = seasonYear;
  planFingerprint_ = fingerprint_;
  planHemisphere_ = hemisphere_;
  planValid_ = true;
  Serial.printf("QuestStore: planned %u days for season-year %u\n",
                static_cast<unsigned>(days),
                static_cast<unsigned>(seasonYear));
  return true;
}
