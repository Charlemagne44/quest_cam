# Quest bank and season-aware daily scheduling

Status: **steps 1–3 implemented** — Gregorian helpers, the `QuestStore` season
plan, the `AppState` date call, and the 64 KB loader/body caps. The 366-prompt
bank in [`data/quests/quests.json`](../data/quests/quests.json) is now readable
by this firmware. The hemisphere setting/API surface (step 4) and the card
copy are the remaining work.

## Decision

The camera keeps a large, curated bank on the card and picks one prompt per
day. There is no runtime generation and no network dependency: the prompt must
be available before Wi-Fi, at boot, on a card that only ever contains files.

The bank is **366 prompts**: 365 for a normal year plus one spare so a leap
year does not force a repeat. Of those, 120 (about one third) carry an optional
seasonal **bias**; the other 246 are unbiased.

The bias is a scheduling preference, not a content rule. Every prompt must be
valid and shootable on any day of the year:

> **Season biases placement, never content.**

That is why "Something spooky!" is a good autumn prompt and "A Halloween
decoration" is not. The first survives the other eleven months; the second
only works for one week and names a date.

## Editorial rules

These are the rules the lint tool enforces mechanically, plus the one it can
only warn about.

- **2–6 words**, at most **63 characters**. The OLED fits 21 characters on a
  line; the title uses one line and the prompt should stay within three.
- **ASCII only.** The Adafruit default font does not render em dashes, curly
  quotes, or other typographic Unicode cleanly.
- Sentence case, no final period. One exclamation mark is allowed, sparingly.
- **No date anchors**: no holidays, months, weekdays, birthdays, or named
  events.
- **No weather or flora mandates**: no snow, rain, fog, frost, autumn leaves,
  cherry blossoms, pumpkins. They fail on the wrong day.
- **The grey-day test**: could this be shot on an overcast Tuesday, indoors or
  out, without waiting for conditions? If not, it is not a core prompt. A
  small optional "fair weather" pack can exist later, but not in the daily
  rotation.
- **One visual idea.** The photographer should know what to point the camera
  at. "Capture the season" fails; "Something preserved" works.
- **Open to more than one reading** where possible. "Something spooky" can be
  a shadow, a mask, a bare room, or a mood.
- **No required people or travel.** Human presence may be implied, but the
  prompt must work without a stranger's consent or a special location.

`tools/quest_lint.py` checks length, word count, ASCII, sentence case,
duplicates, ID format, bias values, and hard date words. It warns on
weather/flora words for editorial review.

## Deck composition

| Group | Count | Purpose |
|---|---:|---|
| Any | 246 | Work any day; fill most of the calendar |
| Spring | 30 | Lean into newness, green, beginnings |
| Summer | 30 | Lean into heat, brightness, slowness |
| Autumn | 30 | Lean into endings, rust, secrets, spooky |
| Winter | 30 | Lean into cold, quiet, shelter, endurance |
| **Total** | **366** | 365 days + 1 leap-day spare |

The deck is curated so that about one day in three carries a seasonal tilt.
The scheduler guarantees that each season's 30 biased prompts are placed in
that season (unless the season has more matching prompts than days, which only
happens after a large expansion).

## Data schema

The device file is a top-level JSON array, same as today:

```json
[
  {"id": "q001", "prompt": "Find a strong shadow"},
  {"id": "q307", "prompt": "Something spooky!", "bias": "autumn"},
  {"id": "q277", "prompt": "The color of heat", "bias": "summer"}
]
```

- `id` — stable, lowercase, unique. Never reuse an ID; capture sidecars refer
  to it. Sequential IDs (`q001`…) are fine because the scheduler ignores file
  order.
- `prompt` — the line shown on the OLED and copied into the capture sidecar.
- `bias` — optional; one of `spring`, `summer`, `autumn`, `winter`. Absent
  means unbiased. Unknown values fall back to unbiased with a serial warning.

Backward compatibility: an old bank without `bias` loads exactly as before.
Old firmware reading a new bank ignores `bias`. The file order has no
scheduling meaning.

## Storage and memory

Paths and fallbacks stay the same:

1. SD: `/quests/quests.json` (normal case)
2. LittleFS: `/quests/quests.json` (fallback, installed by `uploadfs`)
3. Embedded: 12 prompts in [`src/quest_store.cpp`](../src/quest_store.cpp)
   (catastrophic fallback only)

Changes:

- `kBankMaxBytes` in [`src/quest_bank.cpp`](../src/quest_bank.cpp) and
  `kQuestBodyMax` in [`src/device_api.cpp`](../src/device_api.cpp) move from
  **16 KB to 64 KB**. The 366-prompt file is roughly 22 KB.
- `loadFromFilesystem` should allocate `file.size() + 1` (bounded by
  `kBankMaxBytes`) instead of always allocating the maximum.
- The existing atomic save (write a temp file, then rename) stays. A 22 KB
  write is still atomic; only the duration changes.
- Keep the embedded 12-prompt fallback. It is not seasonal; it exists so a
  missing or corrupt filesystem still produces a working camera.

Memory estimate for 366 prompts:

| Allocation | Approx. |
|---|---:|
| Raw JSON read buffer | 22 KB |
| ArduinoJson document (peak) | 35–50 KB |
| Copied string storage | 22 KB |
| `Quest[]` (12 B each on 32-bit) | 4.4 KB |
| Schedule plan (366 × 2 B) | 732 B |

Peak parse is roughly 80–120 KB. The ESP32-S3 has 512 KB SRAM, and quest
loading happens at boot before the network is up, so this is acceptable. Log
`ESP.getFreeHeap()` after load and measure on hardware. If it is tighter than
expected, parse the file directly with `deserializeJson(doc, file)` rather than
copying it into a read buffer first.

At roughly **1,000 prompts** this full-bank-in-RAM approach stops being
comfortable. The expansion path is a fixed-record file (`/quests/quests.dat`,
128-byte records, header with count) plus an offset index; the daily path then
reads one record. That is deliberately deferred; 366 does not need it.

## Scheduling model

### Season-year

Seasons are meteorological: spring starts March 1, summer June 1, autumn
September 1, winter December 1. A **season-year starts March 1**, so winter
(December–February) is never split across two schedules.

```text
seasonYear   = (month >= 3) ? year : year - 1
daysInSeason = 365 + (isLeapYear(seasonYear + 1) ? 1 : 0)
```

The `+ 1` matters: the February at the end of the season-year belongs to the
next calendar year. A season-year beginning March 2023 ends in February 2024,
which has 29 days, so it is 366 days long.

The day index within the season-year:

```text
beforeMarch1 = isLeapYear(year) ? 60 : 59
if (month >= 3)  index = dayOfYear(year, month, day) - beforeMarch1 - 1
else             index = 306 + dayOfYear(year, month, day) - 1
```

`306` is the number of days from March 1 to December 31, and is the same in
leap and common years. Boundary checks are in the test plan below.

### Season runs

The plan is indexed by day-in-season-year (0…364 or 0…365). The four runs are
fixed lengths, with labels chosen by hemisphere:

| Day range | Days | North | South |
|---|---:|---|---|
| 0–91 | 92 | Spring | Autumn |
| 92–183 | 92 | Summer | Winter |
| 184–274 | 91 | Autumn | Spring |
| 275–end | 90/91 | Winter | Summer |

The southern hemisphere does not shift dates; it swaps which local season
label owns each range. The prompt tags keep their meaning ("summer" = the warm
season), so a summer-biased prompt lands in December–February in the south.

`Hemisphere` is a setting, not an inference: NVS namespace `qc_cfg`, key
`hemi` (`0` = north, `1` = south), default north. Expose it over serial
(`HEMI N|S`) and the Settings web tab.

### Plan construction

The plan is a `uint16_t[366]` of bank indices, about 732 bytes. It is rebuilt
when the season-year, the bank fingerprint, or the hemisphere changes.

```text
remaining = [0 .. count-1], shuffled(seed(seasonYear, fingerprint, hemisphere))
for each season run:
    # 1. The season's own prompts, up to the number of days in the run.
    matching = remaining where quest.bias == run.label
    shuffle(matching, seed(seasonYear, label, "matching"))
    picks = first min(run.length, len(matching)) of matching

    # 2. Fill the rest from unbiased prompts. This is what keeps a season's
    #    own prompts from being crowded out by another season's leftovers.
    neutral = remaining where quest.bias == any
    shuffle(neutral, seed(seasonYear, label, "neutral"))
    picks += first (run.length - len(picks)) of neutral

    # 3. Only after the unbiased pool is exhausted do other seasons' prompts
    #    become eligible as filler. This is the soft-bias escape hatch.
    if picks is still short:
        others = remaining not in picks and bias != any
        shuffle(others, seed(seasonYear, label, "others"))
        picks += first (run.length - len(picks)) of others

    # 4. Bank smaller than the year: cycle through the full bank until full.
    if picks is still short:
        cycle = shuffled(all indices, seed(seasonYear, label, "cycle"))
        append from cycle repeatedly until full

    shuffle(picks, seed(seasonYear, label, "placement"))
    plan[run.start .. run.end] = picks
    remaining -= picks
```

Why this shape:

- **No repeats within a season-year** when the bank has at least
  `daysInSeason` prompts. With 366 prompts and a 366-day season-year every
  prompt is used exactly once.
- **Seasonal placement is reliable.** Each season takes all of its matching
  biased prompts first (up to the season length), then fills the rest from the
  unbiased pool. That is what produces the one-in-three tilt without making
  the prompt text seasonal.
- **The bias stays soft in the data.** Matching prompts are prioritized, but
  if a future expansion has more matching prompts than a season can hold, the
  overflow stays in `remaining` and may be picked as a filler later — only
  after the unbiased pool is exhausted. It is never mandatory that a prompt
  appear in its season.
- **Every year reshuffles.** The seed includes the season-year, so the order
  and the rotation of extra prompts change each year.
- **Edits reshuffle.** The seed includes a fingerprint of the bank, so
  uploading a new bank invalidates the old plan. Today's prompt may change;
  that is fine because every capture sidecar stores the prompt at shutter time.

### Determinism

- Fingerprint: FNV-1a over `id`, `prompt`, and `bias` for every entry,
  computed once at load.
- Seed: SplitMix32 over `seasonYear ^ fingerprint ^ hemisphereConstant`.
- Shuffle: Fisher–Yates with xorshift32. No `rand()`, no RTC randomness, no
  state written to NVS.
- The same date, bank, and hemisphere always produce the same prompt, across
  reboots and deep sleep.

### The date is local

`questForDate` takes the camera's **local** calendar date, so a new quest begins
at local midnight, not at midnight UTC. The season-year, the seasonal runs, and
the day index are all computed from that local date. The zone is a POSIX TZ rule
stored on the device; see [sd_layout.md](sd_layout.md#timestamps). Changing the
zone can change today's quest immediately, because it can change today's date.
Photos already taken keep the quest they were shot with.

Free-shoot mode does not change the schedule. It only stops tagging captures for
the rest of the local day; see the README.

### Fallback

If the plan cannot be built (allocation failure) or the bank is empty:

- count == 0 → return the empty quest;
- otherwise → `questAt(seasonDayIndex % count)`.

A small bank (fewer than 365 prompts) still works: the plan builder repeats
indices after the bank is exhausted and logs a warning. The lint refuses to
ship a bank that small.

## Code changes

### `include/gregorian.h` / `gregorian.cpp`

Add pure, host-testable helpers:

```cpp
namespace questcam {
bool isLeapYear(uint16_t year);
uint16_t daysInSeasonYear(uint16_t seasonYear);
uint16_t seasonDayIndex(uint16_t year, uint8_t month, uint8_t day);
}
```

`seasonDayIndex` returns 0…365 relative to March 1 of `seasonYear`, or 0 for
an invalid date (validate first).

### `src/quest_store.h` / `quest_store.cpp`

- Add:

```cpp
enum class QuestBias : uint8_t { Any, Spring, Summer, Autumn, Winter };
enum class Hemisphere : uint8_t { North, South };

struct Quest {
  const char* id;
  const char* prompt;
  QuestBias bias = QuestBias::Any;
};
```

- Parse optional `bias` in `loadFromJson`, defaulting to `Any`.
- Add `questForDate(uint16_t year, uint8_t month, uint8_t day)`, plus
  `setHemisphere` / `hemisphere`.
- Keep `questForDay` for the existing tests and as a fallback; it is no longer
  used by `AppState`.
- Own the plan buffer and fingerprint; free them in `clearJsonBank()` and the
  destructor.
- Rebuild lazily inside `questForDate`; do not rebuild on every call.

### `src/app_state.cpp`

`enterShowQuest()` changes from:

```cpp
current_ = quests_->questForDay(dayOfYear());
```

to:

```cpp
current_ = quests_->questForDate(clock_->year(), clock_->month(),
                                 clock_->day());
```

If `clock_` is null (host tests, partial bring-up), fall back to the same
virtual epoch `dayOfYear()` uses today rather than dereferencing it.
`refreshQuest()` already runs on date, browser-time, and NTP updates, so the
plan invalidates itself when the season-year changes.

### `src/quest_bank.cpp`

- `kBankMaxBytes = 64 * 1024`.
- Read the file size and allocate that, capped at `kBankMaxBytes`, rather than
  always allocating the maximum.
- Keep the SD → LittleFS → embedded order.

### `src/device_api.cpp`

- `kQuestBodyMax = 64 * 1024`.
- `GET /api/status`: include `quest.bias` and the current local `season`.
- `GET /api/quests`: include `bias` for each item. The 366-item response is
  about 22 KB; acceptable for the LAN UI. Paginate if the gallery page begins
  polling it.
- `POST /api/quests`: unchanged semantics, new cap.
- `GET /api/config`: add `hemisphere`.
- Add `POST /api/config` to set `hemisphere` (`{"hemisphere": "north"}`),
  persist to NVS, and call `refreshQuest()`.

### Web UI

Optional for the first cut:

- show a small season/bias badge in the Quest view;
- add a Hemisphere toggle under Settings.

No quest editor is needed. `POST /api/quests` remains the power-user path, and
`pio run -t uploadfs` installs the LittleFS fallback.

## Tests

### Host (`test/test_core`)

Add cases before touching hardware:

- `seasonDayIndex`: March 1 → 0; May 31 → 91; June 1 → 92; August 31 → 183;
  September 1 → 184; November 30 → 274; December 1 → 275; December 31 →
  305; January 1 → 306; February 28 → 364; February 29, 2024 → 365.
- `daysInSeasonYear`: season-year 2023 (ends Feb 2024) → 366; 2024 (ends Feb
  2025) → 365.
- Build a synthetic 366-prompt bank (246 any, 30 per season) and assert:
  - a 365-day season-year contains 365 unique indices, one prompt unused;
  - a leap season-year contains 366 unique indices;
  - all 30 spring prompts appear in the spring run, and likewise for each
    season;
  - the same inputs produce the same plan twice;
  - a different season-year changes the order;
  - southern-hemisphere summer prompts land in December–February;
  - a small bank does not crash and returns a valid index;
  - a bank reload changes the plan.
- Existing `loadFromJson` tests still pass; add one with `bias` and one with an
  unknown bias defaulting to `Any`.

### Device acceptance

- Flash the new firmware and filesystem.
- `STATUS` shows a quest with an ID from the new bank, not `q01` repeatedly.
- Walk dates with `NEXT` across March 1, June 1, September 1, December 1, and
  February 28/29. Confirm the season label changes and the prompt counts per
  season are sensible.
- Remove the SD card, reboot, confirm the LittleFS bank still loads 366.
- `POST /api/quests` with the full file, confirm 366 and atomic replacement.
- Restore a small bank and confirm the fallback behavior.

### CI

Add `python3 tools/quest_lint.py --strict` to the existing test job. It takes
milliseconds and catches length, ASCII, duplicate, and composition mistakes
before the firmware is built.

## Deployment

There are three ways to put the bank on the camera. All of them require the
64 KB loader and scheduler from the code-changes section. Older firmware with
the 16 KB cap ignores the 22 KB file and keeps using the embedded 12.

### 1. SD card (normal path)

The camera loads SD before LittleFS. Format the card FAT32, create `/quests/`,
and copy the file:

```bash
mkdir -p /Volumes/<CARD>/quests
cp data/quests/quests.json /Volumes/<CARD>/quests/quests.json
```

Eject, insert, and reboot. The serial log should say:

```text
Quests loaded: 366 (SD/LittleFS)
```

This is the copy you edit by pulling the card. The web UI is separate; copy
`data/www/` to `/www/` only if you are also updating the page.

### 2. LittleFS fallback

```bash
pio run -t uploadfs
```

This installs the whole of `data/`: `/quests/quests.json`, the web UI, and the
rest. It is the copy the camera uses when no card is present. On Apple Silicon,
PlatformIO's bundled `mklittlefs` may need Rosetta 2; the README has the
workaround. If an SD card with an older bank is inserted, the SD copy wins, so
keep the two in sync or remove the card when testing the fallback.

### 3. HTTP (no card reader)

While the camera is reachable, the web API writes the bank to SD (when mounted)
or LittleFS, validates it, and hot-reloads:

```bash
curl --data-binary @data/quests/quests.json \
  -H 'Content-Type: application/json' \
  http://questcam.local/api/quests
```

This requires `kQuestBodyMax` to be raised to 64 KB. It is the fastest way to
iterate on the bank from a laptop.

### Flash order

1. The helpers, scheduler, bias parsing, and 64 KB caps are already in this
   change.
2. `pio run -t upload`.
3. Put the bank on the SD card (or run `uploadfs`, or POST it).
4. Reboot and confirm `Quests loaded: 366`.
5. Verify a few dates with `STATUS` and `NEXT`; test the leap day with
   `DATE 2024-02-28` then `NEXT`.

An older deployed build will ignore the 22 KB file and fall back to the
embedded 12 until it is reflashed. That fallback is safe, not a brick.

## Migration

Do **not** raise the loader cap without the scheduler. A 22 KB bank loaded by
the old modulo code would spend the first 246 days in the unbiased section and
then bunch the seasonal prompts into the end of the year.

1. **Done:** `gregorian` helpers + unit tests.
2. **Done:** `QuestStore` bias parsing, plan builder, and `questForDate`, plus
   the `AppState` switch.
3. **Done:** the 64 KB caps. The 366-prompt bank is in
   [`data/quests/quests.json`](../data/quests/quests.json).
4. Add the hemisphere setting and API; default north.
5. Run the host tests and `tools/quest_lint.py --strict` (both pass locally).
6. Flash, uploadfs, and walk the season boundaries on hardware.
7. Add the bias badge / hemisphere toggle to the web UI.

Rollback is safe: the 366-prompt bank with `bias` is still valid JSON for old
firmware, but old firmware's 16 KB cap will reject the file and fall back to
the embedded 12 prompts. That is a working camera, not a brick.

## Expansion path

- **Up to ~1,000 prompts:** append entries, rerun the lint, rebuild. The
  scheduler already rotates surplus prompts; no firmware change.
- **Beyond that:** switch to the fixed-record store. The scheduler can keep
  producing a 366-slot plan from an index, reading only the chosen record.
  This is a storage change, not a scheduling change.
- **Packs (optional):** add a `pack` field and an enable list later. The daily
  path does not need to know about them.

## Risks and open questions

| Risk | Mitigation |
|---|---|
| Parse peak memory | Measure heap after load; stream from `File` if needed; fixed-record format after ~1,000. |
| Leap-year off-by-one | The `seasonYear + 1` test cases above are mandatory. |
| Wrong hemisphere | Default north, explicit toggle, serial command. |
| Seasonal prompts feel sparse | The plan reserves each season's biased prompts, so each season has ~30 tilted days; tune the share only if it still feels light. |
| Bank edits change today's quest | Accept; sidecars preserve the prompt that was actually shot. |
| 22 KB `GET /api/quests` response | Fine for the LAN UI; paginate if polling begins. |
| Old firmware on new card | Falls back to embedded 12; note this in release notes. |
| Prompt quality drifts | Lint handles mechanics; the grey-day and June/January tests stay editorial gates. |

Open for later: whether to add a "loose" mode that lets biased prompts appear
off-season deliberately, and whether surface packs ship as separate files or
one merged bank.
