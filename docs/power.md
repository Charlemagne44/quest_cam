# Power — LiPo, RTC, and deep sleep (Stage 4)

Status: **planned** (Stage 4). The firmware is currently USB-first and always on.
This document is the implementation plan for the battery build: a protected
3.7 V LiPo, the XIAO's onboard charger, an I2C RTC, and deep sleep as the
default state.

The short version: **no power switch in v1.** Deep sleep is the off state, the
RTC keeps the daily quest alive, and the case gets a removable switch blank as a
fallback. The one thing that can invalidate this plan is the Sense camera's
unswitched 3.3 V rail — measure the post-capture sleep current before the case
is finalized.

## Decisions

- **Battery:** one protected 3.7 V LiPo on `BAT+` / `BAT−`. Ordered for v1:
  EEMB LP603449-PCM, 1100 mAh typical (1000 mAh minimum), 34.5 × 51 × 6.3 mm,
  JST-PHR-02. A 500 mAh cell remains the small-case fallback.
- **Charging:** the XIAO's onboard SGM40567 charger (4.2 V, ~110 mA) fed from
  USB-C. No external charger module. That charge rate is inside the LP603449's
  4.20 V / 1100 mA limit; its discharge limit is 2.2 A.
- **No power switch in v1.** Deep sleep is the primary off; a switch blank is
  left in the case as a fallback.
- **RTC:** an assembled PCF8523 breakout (0x68) for v1, RV-3028-C7 (0x52) for
  the final PCB. The ordered breakout already has the 32.768 kHz crystal.
  Header is `GND`, `VCC`, `SDA`, `SCL`, `SQW`. Powered from `3V3`; **no coin
  cell** in v1 because `3V3` stays alive in deep sleep.
- **Web UI is a session, not always-on.** WiFi and the server run only during a
  web session or while USB is connected.
- **Acceptance is measured.** Post-capture sleep must be **≤3 mA**, or the
  camera power gate / switch contingency is required.

## Power budget

| State | Current | Notes |
|---|---|---|
| Active, OLED on, WiFi off | ~50–80 mA | current firmware, camera/SD initialized |
| Capture | ~0.4 A peak, ~0.2 mAh per shot | short; not the sizing driver |
| WiFi session | ~100–140 mA | bounded by the session timeout |
| Deep sleep, camera initialized | **~20 mA** | [measured community result](https://github.com/Mjrovai/XIAO-ESP32S3-Sense/issues/1); camera 3.3 V unswitched |
| Deep sleep, camera never initialized | ~1–3 mA | the target floor |
| Deep sleep, camera power-gated | ~1–3 mA | contingent on isolating the camera rail |

Runtime:

| Sleep current | 500 mAh | 1000 mAh |
|---|---|---|
| 20 mA | ~1 day | ~2 days |
| 3 mA | ~7 days | ~14 days |
| 1 mA | ~21 days | ~42 days |

The 20 mA row is why the measurement gate exists. Do not promise a two-week
camera until the post-capture sleep has been measured on the actual build.

## Hardware

![Stage 4 power, RTC, and sense wiring](img/stage4-wiring.png)

*The complete Stage 4 hookup: battery on `BAT+`/`BAT−`, RTC on the shared I2C bus, battery
sense on `D1`, USB detect on `D3`, and the optional camera gate on `D6`. The same drawing
appears in [wiring.md](wiring.md#stage-4-battery--rtc) with the physical harness runs.*

### Battery and charger

- Protected 3.7 V LiPo. The ordered cell is an EEMB LP603449-PCM: 1100 mAh
  typical, 1000 mAh minimum, 34.5 × 51 × 6.3 mm, JST-PHR-02. A 500 mAh cell
  remains the small-case fallback if that outline does not fit.
- Mate it with a JST-PH 2.0 pigtail soldered to the pads, or cut the plug and
  solder 28 AWG leads. `BAT−` is the pad nearest the USB port; `BAT+` is the
  far pad. There is no reverse-polarity protection. On this pack the red wire
  is positive, but the pin order inside the plug is often the opposite of an
  Adafruit or SparkFun pigtail. Meter the plug before mating it.
- Charger: onboard SGM40567 (v1.5 schematic), 4.2 V,
  `ICharge = 24000 / 220k = 110 mA`. The LP603449 takes ~10–12 h; charge
  overnight.
- USB-C is the charge input. The board has 5.1 kΩ CC pull-downs, so C-to-C
  chargers work. No PD or fast charge.
- Charge LED: flashing while charging, off when full; with no battery, red for
  about 30 s.
- Power path: USB runs the system while the charger tops up the battery.
  Plug/unplug can glitch the rail; do not do it mid-capture. If a reset is
  observed, add 100–220 µF on `3V3`.
- No NTC: charge at room temperature. Do not charge a cold cell or in a hot
  car.

### Battery sense

```
BAT+ ── 100k ── D1 (GPIO2) ── 100k ── GND
                         └── 100nF ── GND
```

- 4.2 V becomes 2.1 V at the ADC; the divider draws ~21 µA.
- `analogReadMilliVolts(D1) * 2`, averaged; calibrate against a meter.
- Put the divider on the XIAO side of the optional switch so storage does not
  drain it.

### USB present

```
5V ── 100k ── D3 (GPIO4) ── 100k ── GND
                        └── 100nF ── GND
```

- 5 V when USB is connected, 0 V on battery.
- Avoid `D2`/GPIO3: it is an ESP32-S3 strapping pin (JTAG source). `D3`/GPIO4 is
  free and not a strapping pin.
- Use it for desk mode (keep WiFi/server available) and to suppress low-battery
  sleep while charging.

### RTC

| | v1 (ordered) | final |
|---|---|---|
| Part | Assembled PCF8523 breakout (0x68) | RV-3028-C7 (0x52) |
| Size | ~25 × 21 mm board; chip is 3 × 3 mm with the crystal on the board | 3.2 × 1.5 mm, integrated crystal |
| Header | `GND`, `VCC`, `SDA`, `SCL`, `SQW` | onboard |
| Current | ~0.2 µA | ~45 nA |
| Backup | none; holder empty, `VBAT` tied to GND | none; `VBAT` to GND |

Wiring for the ordered breakout:

```
RTC VCC  ── 3V3          (not the XIAO 5V pin; the board's pull-ups go to VCC)
RTC GND  ── GND
RTC SDA  ── D4 (GPIO5)
RTC SCL  ── D5 (GPIO6)
RTC SQW  ── open         (square-wave output; firmware does not use it)
100nF across VCC/GND
```

- `VBAT` is not on the header. It is the coin-cell holder's positive contact.
  Leave the holder empty and jumper that contact to the holder's GND contact,
  so `VBAT` is not floating. Do not install a CR1220.
- The crystal is already on the board. Do not add another.
- The breakout includes I2C pull-ups (marked 103, 10 kΩ). The OLED usually has
  its own 4.7 kΩ pair. Leave both; do not add a third pair unless a scan fails.
- Shares the OLED bus. Addresses do not conflict: OLED 0x3C/0x3D, PCF8523 0x68,
  RV-3028 0x52.
- The RTC runs from `3V3`, which remains on in deep sleep.
- If the battery is fully drained, the RTC loses time; the web UI/NTP sets it on
  the next session. Add a 0.1 F supercap or CR1220 only if a power switch is
  added later or battery swaps must preserve time; a supercap needs a charge
  resistor/diode from `3V3` because `VBAT` is an input, not a charger.
- On the final PCB, keep the crystal close, with a ground guard, away from the
  buck inductor and camera FPC. The PCF8523's load caps are selectable internal
  (7/12.5 pF), so a discrete build uses a CL=12.5 pF crystal and no external
  caps. The RV-3028's integrated crystal is the final-board choice.

### Optional camera power gate (contingency)

If the measured post-capture sleep is ~20 mA, the camera's 3.3 V is the leak.
The targeted fix:

- P-FET (AO3401) in the camera FPC's 3.3 V feed: source to `3V3`, drain to the
  camera, gate to `D6` (GPIO43) with a 100 kΩ pull-up to `3V3`.
- Keep the SD slot powered; gate only the camera.
- Drive `D6` low to power the camera for a capture; high to turn it off.
- Set the camera data/SCCB pins to inputs before gating to avoid back-powering
  through the FPC.
- Test `esp_camera_deinit()` / re-init. If re-init is unreliable, reboot after
  each capture or use the camera's `PWDN` pin instead.
- Try the software standby (stop XCLK, sensor power-down register) and a `PWDN`
  lift before cutting 3.3 V.

### Optional switch (deferred)

- A 1 A slide or latching switch on `BAT+` is the fallback if the camera gate is
  not viable.
- It disconnects the charger too: off = no charging. USB still powers the board
  with the switch off, so "off + cable" means on but not charging.
- It cuts `3V3`, so the RTC then needs a backup (0.1 F supercap or CR1220).
- Leave a removable switch blank in the case CAD now; decide after the sleep
  measurement.

## Firmware

### New `PowerManager`

Responsibilities:

- Sample `D1`/`D3` every few seconds; expose `batteryMillivolts()`,
  `batteryPercent()`, `usbPresent()`.
- Track `lastActivityMs` (shutter, serial, HTTP request) and the web-session
  deadline.
- Own the sleep sequence and wake-cause decoding.
- Low-battery policy: warn at 3.5 V, refuse or abort capture at 3.4 V, and sleep
  at 3.35 V when USB is absent. USB present keeps the device awake for charging
  and desk use.

Pure helpers (`batteryPercentFromMillivolts`, `isLowBattery`) go in a
host-testable header/source, like `capture_naming` and `text_wrap`.

### `QuestClock` + RTC

Keep the RTC behind a small interface so `QuestClock` and the host tests do not
depend on I2C or a specific chip:

```
class RtcSource {
 public:
  virtual bool begin() = 0;
  virtual bool lostPower() = 0;
  virtual bool readEpoch(uint32_t& epoch) = 0;
  virtual bool writeEpoch(uint32_t epoch) = 0;
};
```

- `Pcf8523Rtc` implements it with `RTClib`; an `Rv3028Rtc` can replace it later.
- Initialize `Wire` (normally `DisplayView::begin()`) before probing the RTC.
- Add `TimeSource::Rtc = 3`; `timeSourceName()` returns `"rtc"`.
- `QuestClock::begin(RtcSource* rtc = nullptr)`: after NVS, read the RTC. If
  `!lostPower()` and the time is plausible, use it; otherwise keep the
  NVS/virtual date.
- `setEpoch()`: on NTP/browser time, also write the RTC.
- `advanceDay()` / `setDate()`: also write the RTC, or the next boot will jump
  back.
- `nowEpoch()` stays `millis()`-based while awake. Deep sleep reboots the ESP32,
  so `begin()` re-reads the RTC; no sleep-duration arithmetic is needed.
- `TIME` and `STATUS` print the source (`rtc`, `ntp`, `browser`, `virtual`).

Integration points: [clock.cpp](../src/clock.cpp),
[device_api.cpp](../src/device_api.cpp) (browser time), [main.cpp](../src/main.cpp)
(NTP).

### `CaptureService` lazy init

Split `begin()`:

- `beginStorage()`: mount SD, load the sequence, create `/captures`. Needed for
  the web UI and captures.
- `beginCamera()`: initialize the camera only on the first capture;
  `endCamera()` after the capture.
- `endStorage()`: `SD.end()` before sleep; the web session re-mounts it.
- Boot does not mount SD just to read the quest bank; use LittleFS/embedded, then
  refresh from the SD copy when storage is first mounted.

If the camera is power-gated, `endCamera()` also drives `D6` high.

### `main` state machine

States: `Boot → Quest → Capturing → Saved → Idle → Sleep`, plus `WebSession`.

- On boot, read the wake cause. `ESP_SLEEP_WAKEUP_EXT0` = shutter; cold boot =
  power-on.
- Read the RTC, refresh the quest, and show it before initializing the camera or
  SD.
- Remove the 500 ms `delay(500)` (or gate it on `usbPresent()`); fast boot is
  part of the UX.
- Check the shutter level at boot so a press during boot is not lost.
- Add serial `SLEEP` (force the sleep sequence) and `POWER` (battery mV/percent,
  USB present, RTC source) for bench testing.
- Short press: capture. Long press (~2 s): toggle free shoot (implemented; see
  the README). The long press is **taken**, so the web-session trigger needs a
  different gesture. Candidates: a longer hold (~5 s), or a double press.
  Decide this before wiring the session policy below.
- Idle timeout: 60 s with no input and **no active web session** → display off →
  sleep. During a web session, the 10-minute no-request timeout governs instead.
- USB present: desk mode; ignore the 60 s idle timeout, keep WiFi/server
  available, and sleep only after 10 min with no client.
- Before sleep: `SSD1306_DISPLAYOFF`, `endCamera()`, `endStorage()`,
  `WiFi.disconnect(true); WiFi.mode(WIFI_OFF);`, then
  `esp_sleep_enable_ext0_wakeup(GPIO_NUM_1, 0); esp_deep_sleep_start();`.

### Web session and WiFi policy

The current firmware brings WiFi up at boot and keeps it up. For battery, make
the web UI a session:

- No WiFi at boot on battery by default. If USB is present at boot, start a
  session automatically (desk mode).
- A deliberate gesture starts the session (not the ~2 s free-shoot long press;
  see above): connect STA or fall back to AP, start the server, show the URL on
  the OLED.
- Session timeout: 10 min without an HTTP request; reset on every request.
  While the page is open it sends a lightweight heartbeat every 60 s, so reading
  a long page does not end the session.
- USB present keeps the session available.
- On timeout: stop the server, disconnect WiFi, return to the quest, and sleep.
- The UI must tolerate a cold start and a short connection window; do not assume
  a persistent socket.

### Display

Add `sleep()` (display off) and `wake()`. Show the battery percentage and a
"hold for web" hint on the quest screen.

## Implementation sequence

New files:

- `include/power_math.h` / `src/power_math.cpp` — battery curve and thresholds,
  host-tested.
- `include/power_manager.h` / `src/power_manager.cpp` — ADC sampling, USB
  detection, activity timer, sleep sequence.
- `include/rtc_source.h` / `src/rtc_source.cpp` — `RtcSource` interface and
  `Pcf8523Rtc`; an `Rv3028Rtc` later. Add `adafruit/RTClib` to the main and
  `bringup_rtc` `lib_deps`.
- `src/bringup/rtc_hello/main.cpp`, `src/bringup/sleep_current/main.cpp`.

Steps:

1. **Bring-up sketches** (mirror `src/bringup/`):
   - `rtc_hello`: I2C scan, read/write the PCF8523, print `lostPower` and the
     time, and verify the time survives a power cycle.
   - `sleep_current`: serial-selectable modes — sleep only, camera init/deinit,
     SD mount/end — for the bench protocol below.
   - Add `bringup_rtc` and `bringup_sleep` environments to `platformio.ini`.
2. **`PowerManager`** + `power_math` + host tests.
3. **`QuestClock` RTC** (`TimeSource::Rtc`, read on boot, write-back through
   `RtcSource`).
4. **`CaptureService` lazy init** (`beginStorage`, `beginCamera`, `endCamera`,
   `endStorage`).
5. **`main` + `DisplayView`** state machine, sleep/wake, fast boot.
6. **Web session** (`QuestNetworkManager` start/stop, `DeviceApi` activity
   timestamp).
7. **Measure and gate** before the final case revision; run Stage 4.5 if needed.
   Reserve 34.5 × 51 × 6.3 mm for the ordered LP603449.

## Measurement and acceptance

### Bench protocol

Use a multimeter in series with the battery (µA/mA) or a PPK2/Joulescope.

1. Camera FPC unplugged, SD inserted, OLED off, sleep-only sketch → floor.
2. Same with SD removed → SD contribution.
3. Camera initialized then deinited → the 20 mA delta.
4. Full firmware after a capture → the real number.
5. Record the charge current with a USB meter (~110 mA, tapering).

### Acceptance criteria

- RTC keeps the correct date across ≥14 days of deep sleep (or a simulated sleep
  sequence).
- Post-capture sleep **≤3 mA**. Otherwise document the camera-gate or switch
  decision before finalizing the case.
- 1000 mAh: ≥10 days of daily use (one quest plus a few web sessions); 500 mAh:
  ≥5 days.
- Charging over USB-C works with the device asleep or awake; the charge LED
  behaves as documented.
- Low-battery warning at 3.5 V, cutoff at 3.35 V, no brownout during capture.
- Web session starts on its dedicated gesture and stops after the idle timeout.
  The ~2 s long press toggles free shoot and does not start a session.

## Contingencies

| Symptom | Likely cause | Action |
|---|---|---|
| ~20 mA post-capture sleep | camera 3.3 V not switched | software standby → PWDN lift → camera P-FET → battery switch |
| ~3 mA floor, no lower | SD/mic/board idle | measure with SD removed; consider gating the Sense board's 3.3 V |
| RTC time wrong after boot | `lostPower()` / dead battery | fall back to NVS; web UI/NTP sets it |
| RTC not found | address, pull-ups, wiring | scan 0x68/0x52; check D4/D5 |
| Re-init fails after camera power cycle | driver limitation | reboot after capture, or use PWDN |
| Reset when unplugging USB | rail transient | 100–220 µF on 3V3; do not unplug mid-capture |

## BOM (Stage 4)

| Part | Spec | Notes |
|---|---|---|
| LiPo | EEMB LP603449-PCM, 1100 mAh typical | 34.5 × 51 × 6.3 mm, JST-PHR-02. 500 mAh fallback if the case is tight |
| RTC | PCF8523 breakout (v1, ordered) / RV-3028-C7 (final) | 0x68 / 0x52. Header: GND, VCC, SDA, SCL, SQW |
| Crystal | on the v1 breakout | discrete 32.768 kHz, CL=12.5 pF, only for a bare PCF8523 |
| Resistors | 4 × 100 kΩ, 4.7 kΩ pull-ups | dividers + I2C |
| Caps | 3 × 100 nF, 100–220 µF | RTC + two dividers + rail |
| P-FET | AO3401 + 100 kΩ | optional camera gate |
| Switch | 1 A slide/latch | deferred; case blank |
| Backup | 0.1 F supercap or CR1220 | only if a switch is added |

## Open questions

1. Can the camera's 3.3 V be isolated from the SD slot cleanly? Check the
   expansion board and measure with the camera FPC unplugged.
2. Does `esp_camera_deinit()` + re-init work reliably on the target driver
   version?
3. What is the SD card's idle current in the chosen card?
4. What is the measured post-capture sleep current?
5. Case volume versus the ordered cell (EEMB LP603449, 34.5 × 51 × 6.3 mm). A
   500 mAh cell is the fallback if that outline does not fit.
6. ~~Local-midnight quest rollover.~~ Resolved: the quest day is the local date
   under a POSIX TZ rule stored in NVS (`qc_cal` / `tz`), set from the web page
   or serial `TZ`. The RTC should keep **UTC** and the zone stays in NVS, so
   `TimeSource::Rtc` plugs into the same epoch the clock already uses.
7. Which gesture starts a web session now that the ~2 s long press is free shoot?
