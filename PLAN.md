# Quest Camera — Staged Development Plan

Build a USB-first “quest camera” on the XIAO ESP32-S3 Sense + SSD1306 OLED: local daily quests, shutter capture to microSD with paired metadata, then WiFi sync/fetch, and finally a LiPo-powered, RTC-backed deep-sleep build when the printed case is ready.

## Decisions locked in

- **Power:** USB-C for bring-up; **LiPo + RTC + deep sleep for the case stage**. The XIAO's onboard SGM40567 charger (4.2 V, ~110 mA) handles USB-C charging, so no external charger module is needed. v1 has **no power switch**: deep sleep is the default, with a removable switch blank in the case as a fallback. The ordered v1 RTC is an assembled PCF8523 breakout (RV-3028 on the final PCB). It keeps the daily quest across sleep; no coin cell because `3V3` stays alive in deep sleep. The ordered cell is an EEMB LP603449-PCM. Full plan: [docs/power.md](docs/power.md).
- **Time and shooting:** one quest per **local** day under a POSIX TZ rule (set from the web page, stored in NVS; the clock stays UTC). Retakes are unlimited and all carry the day's quest. A ~2 s hold switches to **free shoot** (no quest tag) until local midnight or another hold. Timestamps are local with a UTC offset.
- **Quests:** Hybrid — curated **local list** first (firmware or microSD JSON); **WiFi fetch** after capture + pairing works.
- **Toolchain:** PlatformIO + Arduino framework, board `seeed_xiao_esp32s3`, **OPI PSRAM** enabled (required for camera).
- **Storage:** microSD on the Sense expansion board (`SD.begin(21)`). Pair each JPEG with a sidecar JSON (quest id, prompt text, timestamp, `synced` flag).
- **Backend catalog:** Designed early as a contract; implemented after device MVP (stage 2+) — not blocking hardware bring-up.

## Hardware map (freeze this early)

```mermaid
flowchart LR
  subgraph board [XIAO_ESP32S3_Sense]
    MCU[ESP32S3]
    Cam[OV2640_or_OV3660]
    Mic[PDM_mic_unused_v1]
    SD[microSD]
    Chg["SGM40567 charger<br/>4.2 V / ~110 mA"]
  end
  OLED[SSD1306_128x64_I2C]
  Btn[Shutter_button]
  USB[USB_C]
  Bat["EEMB LP603449<br/>3.7 V, 1100 mAh"]
  RTC["PCF8523 (0x68)<br/>RV-3028 (0x52)"]
  DivB["Battery sense<br/>100k / 100k"]
  DivU["USB detect<br/>100k / 100k"]
  Gate["Camera P-FET<br/>optional"]
  MCU --> Cam
  MCU --> SD
  MCU -->|"SDA D4 / SCL D5"| OLED
  Btn -->|"D0 INPUT_PULLUP"| MCU
  USB --> Chg
  Chg --> MCU
  Bat -->|"BAT+ / BAT-"| Chg
  RTC -->|"SDA D4 / SCL D5"| MCU
  MCU -->|"3V3 (no coin cell)"| RTC
  Bat --> DivB
  DivB -->|"D1"| MCU
  USB --> DivU
  DivU -->|"D3"| MCU
  MCU -->|"D6 (optional)"| Gate
  Gate --> Cam
```

| Part | Pins / notes |
|------|----------------|
| OLED 4-pin | `VCC→3V3`, `GND→GND`, `SDA→D4`, `SCL→D5` (addr usually `0x3C`) |
| Shutter | `D0` to GND, internal pull-up; short press = capture |
| Camera / SD | Already wired on Sense hat — do not reuse SPI pins `D8/D9/D10` or CS `GPIO21` |
| Antenna | Install the included U.FL antenna before WiFi tests |
| Battery (case) | Ordered: EEMB LP603449-PCM, 1100mAh typical, 34.5×51×6.3mm, JST-PHR-02 to `BAT+/BAT−`. Meter the plug; its pin order is often reversed. No switch in v1. |
| RTC | Ordered: assembled PCF8523 breakout (`0x68`). Header `GND`/`VCC`/`SDA`/`SCL`/`SQW`; `SQW` open; coin holder empty and its `+` jumpered to GND. RV-3028-C7 (`0x52`) on the final PCB. |
| Battery sense | `BAT+ → 100k → D1 → 100k → GND`, 100nF; `analogReadMilliVolts(D1) * 2`. |
| USB detect | `5V → 100k → D3 → 100k → GND`, 100nF; 5V on USB, 0V on battery. Avoid `D2`/GPIO3 (ESP32-S3 strapping pin). |
| Camera power gate (optional) | P-FET AO3401 on the camera FPC 3.3V feed, gate `D6` (GPIO43); contingency if post-capture sleep measures ~20mA. |

**Extra BOM:** solderless breadboard, DuPont jumpers, microSD ≤32GB FAT32, tactile button (6×6mm), header pins if the board isn’t pre-pinned, 28 AWG stranded wire + heat shrink (for the soldered harness), a JST-PH 2.0 pigtail for the ordered EEMB LP603449-PCM, the ordered PCF8523 breakout (crystal already fitted; no separate crystal), 4 × 100kΩ resistors, 3 × 100nF, 100–220µF. I2C pull-ups are on the OLED and the RTC breakout. Optional AO3401 P-FET for the camera gate, optional 1A switch only as a fallback. RV-3028-C7 waits for the final PCB.

---

## Stage 1 — Pre-arrival (software + prep only)

Repo lives in this folder. Build the skeleton so day-one hardware work is “wire + upload,” not architecture.

1. **Scaffold PlatformIO project**
   - `platformio.ini` for `seeed_xiao_esp32s3`, Arduino, `board_build.arduino.memory_type = qio_opi` (or equivalent PSRAM flag), monitor 115200.
   - Folders: `src/`, `include/`, `data/quests/`, `docs/`, `cad/` (placeholder).

2. **Firmware modules (compile-checked, no hardware required for most)**
   - `QuestStore` — load quest bank from embedded array or LittleFS/SD JSON; pick “today’s” quest by day-of-year index (RTC/NTP later; until then use boot counter or serial-set date).
   - `DisplayView` — wrap/scroll quest text for 128×64 (U8g2 or Adafruit SSD1306); mockable interface so logic is testable.
   - `CaptureService` — interface: `capture(quest) → { jpg_path, meta_path }`; stub implementation that writes fake files on host or no-ops until board arrives.
   - `MetaWriter` — schema e.g. `{ "quest_id", "prompt", "captured_at", "image", "synced": false }`.
   - `AppState` FSM: `ShowQuest → Ready → Capturing → Saved → (optional) Sync`.

3. **Docs**
   - `docs/wiring.md` — pin table, wiring diagrams, and BOM.
   - `docs/sd_layout.md` — `/quests/quests.json`, `/captures/<id>.jpg` + `.json`.
   - `docs/api-sketch.md` — device HTTP API. Stage 3.5 turned the original sync sketch into the API the onboard web UI uses.

**Exit criteria:** Project builds in PlatformIO; quest rotation + metadata schema documented; shopping list ordered.

**Stage 1 status: complete.** Virtual clock and capture sequence persist in NVS, the quest bank can load from LittleFS with an embedded fallback, and host tests cover calendar math, text wrapping, capture naming, and JSON quest loading. See the README for commands.

---

## Stage 2 — Post-arrival, pre-breadboard (bring-up in isolation)

USB-powered only. One subsystem at a time.

1. **Board sanity:** blink user LED (`GPIO21` — note conflict with SD CS when SD is mounted; use serial logs as primary status once SD is in play).
2. **Camera → SD:** Seeed “save JPEG to SD” path; verify files on a computer. Fix PSRAM / frame size if init fails.
3. **Header / harness wiring:** connect OLED and shutter per [docs/wiring.md](docs/wiring.md).
4. **OLED alone:** `Wire` on 5/6, “Hello Quest” — confirm address (`0x3C` vs `0x3D`).
5. **Button alone:** debounce on `D0`, serial print on press.

**Exit criteria:** Each peripheral works independently; known-good pin map validated on *your* units.

**Stage 2 status: complete.** The breadboard prototype is wired (OLED, shutter, camera/SD) and all four bring-up sketches pass. See [docs/bringup.md](docs/bringup.md).

---

## Stage 3 — Breadboard integrated, pre-CAD

Wire OLED + button on the breadboard for integrated testing; Sense hat attached; USB power. The breadboard is a test bench — once the loop works, transfer the same five connections to a soldered harness ([docs/wiring.md](docs/wiring.md)) so the prototype can be picked up and fitted to the case.

1. **Real capture (done).** `CaptureService` now mounts SD, initializes the camera, captures `esp_camera_fb_get()`, writes `/captures/capture_YYYYMMDD_NNNNNN.jpg`, and writes the matching sidecar JSON. It skips stems already on the card and reports camera/SD readiness in `STATUS`. Verify on hardware, then move to the loop below.
2. **MVP product loop**
   - Boot → show today’s local quest on OLED (word-wrap / multi-page if long).
   - Shutter → capture JPEG → write sidecar JSON → OLED “Saved” + quest id.
3. **Reliability**
   - Handle SD missing, camera init fail, brownout (short OLED message).
   - Unique filenames; never overwrite without intent.
4. **Onboard UI step (pivoted from server sync)**
   - The camera joins a saved network (or opens its access point) and serves the UI itself: gallery, delete, download-all, network management, clock, quest editing.
   - Quests load from SD, then LittleFS, then the embedded bank.
   - Server push (`POST /captures`) is deferred to the optional vault in [docs/sync-plan.md](docs/sync-plan.md).
5. **CAD inputs freeze**
   - Measure stack height (board + camera + OLED + button + USB clearance).
   - Decide openings: lens, OLED window, shutter, USB-C, reset/boot access, antenna.
   - Document keep-out for Sense B2B connector and SD slot access (or assume card stays inserted).

**Stage 3 status:** real capture and the onboard web app are implemented (see Stage 3.5); remaining work is hardware verification, the long download/capture edge cases, and the CAD inputs.

**Exit criteria:** You can complete a full “read quest → shoot → find paired files on SD” session without a computer except for initial flash. Mechanical constraints written in `cad/REQUIREMENTS.md`.

---

## Stage 3.5 — Onboard web app

The camera is the catalog. Photos stay on the 32 GB microSD (FAT32, JPEG +
sidecar JSON, readable on any computer), and the ESP32 serves the whole web UI
itself — over a known 2.4 GHz network, or its own AP when there is none. No
server, no desktop app, no account. **No new hardware**; fit the U.FL antenna
before the first scan.

The card is the single copy, so "Download all" is a first-class feature and an
optional server-side vault is deferred to a later stage
([docs/sync-plan.md](docs/sync-plan.md)).

Full milestones, asset budget, serving rules, and API:
[docs/onboard-plan.md](docs/onboard-plan.md).

**Exit criteria:** with no computer involved, a phone joins the camera and
browses, deletes, downloads, and reconfigures it; pull the card and the same
photos are readable in any file browser with their quest sidecars intact.

**Stage 3.5 status:** implemented — firmware and filesystem build, 48 host tests
pass, and the web assets are committed and checked in CI. Remaining work is
hardware verification: AP join, home-network join, gallery, delete, and
download-all. `pio run -t uploadfs` needs Rosetta 2 on Apple Silicon; CI builds
the image on Ubuntu.

---

## Stage 4 — Post-CAD / print + battery + RTC

Full power plan: [docs/power.md](docs/power.md). The existing USB-first firmware
stays the bring-up baseline; this stage makes it portable.

1. **Print & fit-check** dry assembly (USB still OK). Leave a removable switch
   blank and space for the RTC carrier.
2. **Power characterization, before the final case revision.** The ordered cell's
   outline is 34.5 × 51 × 6.3 mm.
   - Measure deep sleep with the camera FPC unplugged, SD in and out, and after
     camera init/deinit.
   - Record the post-capture sleep current. Target **≤3mA**. If it is ~20mA,
     the camera's 3.3V is unswitched and the camera gate (Stage 4.5) or a switch
     is required.
3. **Battery install:** the ordered EEMB LP603449-PCM, JST-PH to `BAT+/BAT−`;
   meter the plug before mating. No switch in v1. Verify the charge LED, charge
   current (~110mA), and USB-C charging. See
   [Seeed battery docs](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/).
4. **RTC install:** the ordered PCF8523 breakout on the I2C bus (`VCC` to `3V3`,
   `SQW` open, coin holder empty with its `+` jumpered to GND). Verify the date
   survives deep sleep and that NTP/browser time writes back to the RTC.
5. **Firmware for portable use**
   - `PowerManager` for `D1` battery and `D3` USB; low-battery warning/cutoff.
   - Lazy camera/SD init; remove the 500ms boot delay; show the quest before
     initializing the camera.
   - Deep sleep after 60s idle; `ext0` wake on `D0`; OLED off; camera/SD deinit;
     WiFi off.
   - Web session (WiFi/AP + server, 10-minute no-client timeout); USB desk mode.
     The trigger gesture is open: the ~2 s long press now toggles free shoot.
   - RTC as `TimeSource::Rtc`; NTP/browser update it; `advanceDay`/`setDate`
     write it.
6. **Field test:** multi-day quest rotation, sleep/wake, a full charge cycle, a
   web session, and paired captures.

**Exit criteria:** Pocketable unit runs ≥10 days of daily use on 1000mAh
(≥5 days on 500mAh), charges over USB-C, wakes on the shutter, keeps the correct
date across sleep, and still pairs quest + photo correctly. Post-capture sleep
is measured and ≤3mA, or the camera-gate/switch decision is documented.

**Stage 4 status: planned.** The architecture and measurement gate are defined
in [docs/power.md](docs/power.md); no battery/RTC/deep-sleep code is on `main`
yet.

---

## Stage 4.5 — Camera power gate (contingency)

Only if Stage 4 measures ~20mA post-capture. The Sense camera has no `PWDN` GPIO
(`pin_pwdn = -1`) and `esp_camera_deinit()` does not remove its 3.3V. Options, in
order:

1. **Software standby:** stop the camera XCLK and write the sensor power-down
   register; measure.
2. **PWDN lift:** if the camera FPC `PWDN` pin is tied to GND, lift it and wire
   it to `D6`; measure.
3. **Camera P-FET:** AO3401 on the camera FPC 3.3V feed, gate `D6`, 100kΩ
   pull-up; keep the SD slot powered.
4. **Battery switch fallback:** add an RTC backup (0.1F supercap or CR1220)
   because `3V3` goes away when the switch is off.

**Exit criteria:** post-capture sleep ≤3mA, or the switch is installed and the
RTC backup is verified.

---

## Suggested repo layout (Stage 1 deliverable)

```
quest_camera/
  platformio.ini
  src/
    main.cpp
    quest_store.cpp / .h
    display_view.cpp / .h
    capture_service.cpp / .h
    app_state.cpp / .h
  data/quests/quests.json
  docs/wiring.md
  docs/power.md
  docs/sd_layout.md
  docs/api-sketch.md
  cad/REQUIREMENTS.md
```

## Out of scope until later

- Microphone / audio quests
- On-device image preview on OLED (too small; skip v1)
- Polished mobile app (backend web gallery is enough for catalog v1)
- Production PCB (breadboard → wired proto in case is fine for v1)
- Power switch (deferred; the camera power gate is the preferred fix)

## Risk notes for a hardware beginner

- **Camera + WiFi + OLED concurrently** can stress power/RAM — bring up in isolation first (Stage 2).
- **GPIO21** is both user LED and SD CS — don’t fight the LED once SD works.
- Always attach the **antenna** before blaming WiFi code.
- Format microSD **FAT32**; cards >32GB often fail on these boards.
- **The camera is the sleep-current risk.** The Sense camera has no `PWDN` GPIO; `esp_camera_deinit()` is not a power-down. Lazy init only helps before the first capture. Measure the post-capture current; gate the camera if it is ~20mA.
- **Don't promise two weeks before measuring.** 20mA is a ~1–2 day camera; 3mA is ~1–2 weeks; 1mA is weeks.
- **The RTC has no coin cell in v1.** It runs from `3V3` during deep sleep; a fully drained battery loses time, and the web UI/NTP resets it. Adding a switch later requires an RTC backup.
- **SD card idle current is unknown.** Measure with the card in and out; it may set the floor.
