# Quest Camera

A standalone daily-quest camera built on a Seeed Studio XIAO ESP32-S3 Sense, a
0.96" SSD1306 OLED, a PCF8523 RTC, and a custom 3D-printed enclosure (Case v6).

Each local day, the camera displays one photography prompt from a curated
366-prompt bank. Press the shutter and it saves a JPEG plus paired JSON sidecar
to microSD. No server, no account, and no mobile app: the camera serves its own
web gallery and settings UI directly over Wi-Fi, and pulling the FAT32 card
gives you plain files readable anywhere.

<p align="center">
  <img src="docs/photos/assembled-front.jpg" alt="Assembled Quest Camera, front view with lens, shutter, and USB-C" width="48%" />
  <img src="docs/photos/assembled-back.jpg" alt="Assembled Quest Camera, rear view with OLED showing a daily quest" width="48%" />
</p>

## How it works

- **Daily quest & free shoot:** One deterministic prompt per local calendar day
  from a 366-prompt seasonal bank (`data/quests/quests.json`), with unlimited
  retakes. Every capture records the active prompt and local timestamp with UTC
  offset in both the JSON sidecar and EXIF metadata.
- **Single-button controls (`D0`):**
  - **Short press:** wake from deep sleep, or capture a photo when awake.
  - **~2 s hold:** toggle **Free shoot** (untagged photos until local midnight
    or another hold).
  - **5 s hold:** enter deep sleep immediately.
- **Power & sleep:** Wakes on shutter press (`EXT0`), pre-warms the camera
  lazily on wake, keeps time across sleep via the PCF8523 RTC, and sleeps
  automatically after 5 minutes of inactivity (configurable via serial).
- **Boot-time time sync:** Restores the clock from the RTC so the quest appears
  immediately, then—if a saved Wi-Fi network connects—runs a bounded NTP sync
  (30 s) that replaces the restored time and writes it back to the RTC. No
  network or no NTP reply leaves the RTC clock standing.
- **Onboard web UI:** Joins a remembered 2.4 GHz network (up to 10 profiles in
  NVS) or falls back to its own WPA2 access point (`QuestCam-XXXX`). Serves a
  pre-gzipped single-file UI with Quest status, grouped-stack Gallery + ZIP
  download-all, Wi-Fi manager, clock/timezone sync, and self-hosted OTA updates.
- **3D-printed enclosure & manual:** Parametric OpenSCAD shell
  (`cad/quest_case_v6.scad`) with ready-to-print STLs in `cad/renders/v6/stl/`
  and a printable 16-page quick-start booklet in [`docs/quickstart/`](docs/quickstart/README.md).

<p align="center">
  <img src="docs/quickstart/assets/figures/gallery-ui.png" alt="Onboard web UI on desktop and phone in light and dark themes" width="85%" />
</p>

## Hardware summary

<p align="center">
  <img src="cad/renders/v6/final/hero-front34.png" alt="Quest Camera Case v6 front three-quarter render" width="48%" />
  <img src="docs/quickstart/assets/renders/back34-lit.png" alt="Quest Camera Case v6 rear view with lit OLED" width="48%" />
</p>

| Component | Part |
|---|---|
| MCU + camera + SD | Seeed Studio XIAO ESP32-S3 Sense (OV2640/OV3660, 8 MB OPI PSRAM, microSD) |
| Display | 0.96" SSD1306 128×64 I2C OLED (`D4` SDA / `D5` SCL) |
| Shutter | 6 × 6 mm tactile switch (`D0` to `GND`) |
| RTC | PCF8523 I2C breakout (`0x68`, shared I2C bus) |
| Battery | EEMB LP603449-PCM 3.7 V 1100 mAh LiPo on `BAT+`/`BAT−` (onboard USB-C charger) |
| Storage | microSD ≤ 32 GB, FAT32 |
| Enclosure | 3D-printed Case v6 (`69 × 64 × 31.2 mm` over bezel) |

See [docs/wiring.md](docs/wiring.md) for the pin map, harness runs, and full BOM.

## Build & flash

Requires [PlatformIO](https://platformio.org/) (CLI or IDE extension).

```bash
pio run                 # build firmware
pio run -t upload       # flash firmware
pio run -t uploadfs     # flash LittleFS (quest bank + pre-gzipped web UI)
pio device monitor      # 115200 baud serial console
```

> On Apple Silicon, PlatformIO's bundled `mklittlefs` is an `x86_64` binary. If
> macOS reports `Bad CPU type in executable`, install Rosetta 2
> (`softwareupdate --install-rosetta`), or copy `data/www/` to `/www/` on the
> microSD card (the firmware serves SD `/www/` ahead of LittleFS).

`data/` ships `/quests/quests.json` (366 prompts) and the pre-gzipped web UI
(`data/www/index.html.gz`, built from `web/index.html` via
`python3 tools/build_web.py`).

## First connection & web UI

1. **Access point fallback (no saved networks):** On first boot, the camera
   opens `QuestCam-XXXX` and shows a QR code for `http://192.168.4.1/` on the
   OLED for 15 seconds, with the network name and WPA2 password beside it. Join
   the access point, then scan the QR code or open `http://192.168.4.1/` to scan
   for and add your 2.4 GHz network.
2. **Serial provisioning:**
   ```text
   NET ADD MyNetwork|my-passphrase
   NET RETRY
   ```
3. **Home / hotspot mode:** When the camera joins a saved network at startup it
   leaves the quest on screen; type `QR` on serial to show a QR code for
   `http://<ip>/` for 10 seconds. Later connection changes also show the QR
   automatically. Open `http://questcam.local/` (Apple and Windows) or the IP
   from `STATUS` instead if you prefer.

On first visit, the browser sends the current clock and POSIX time zone rule
(for example `EST5EDT,M3.2.0,M11.1.0`) to the camera so daily quests roll over
at local midnight and daylight saving updates automatically.

## Photo storage

Photos live on FAT32 microSD at `/captures/capture_YYYYMMDD_NNNNNN.jpg` with a
matching `.json` sidecar and `/captures/index.jsonl` for fast gallery paging.
See [docs/sd_layout.md](docs/sd_layout.md) for the exact schemas.

## Serial commands (115200 baud)

| Command | Effect |
|---|---|
| `SHOT`, `CAPTURE`, or bare Enter | Capture a JPEG + sidecar to `/captures` |
| `FREE` | Toggle free-shoot mode |
| `DATE` / `DATE YYYY-MM-DD` | Show or set local date |
| `NEXT` | Advance one day (testing) |
| `TIME` | Show local time, epoch, clock source, and time zone |
| `TZ` / `TZ <posix>` | Show or set POSIX TZ rule (e.g. `EST5EDT,M3.2.0,M11.1.0`) |
| `STATUS` | Date, quest, mode, phase, camera/SD, RTC, and Wi-Fi status |
| `NET` / `NET LIST` / `NET SCAN` | Inspect Wi-Fi status, saved profiles, or nearby APs |
| `NET ADD ssid\|pass` / `NET DEL ssid` | Save or forget a Wi-Fi profile |
| `NET RETRY` / `NET CLEAR` | Reconnect now, or clear all profiles (opens AP) |
| `NET AP` | Open the AP now without deleting saved profiles (`NET RETRY` returns) |
| `QR` | Re-display the current connection QR on the OLED |
| `INDEX REBUILD` | Rebuild `/captures/index.jsonl` from sidecars |
| `ORIENT` / `ORIENT 0-3` | Show or override camera `vflip`/`hmirror` bits live |
| `SLEEP` / `SLEEP ON\|OFF\|<sec>` | Enter deep sleep now, or configure idle auto-sleep |
| `HELP` | Print command list |

## Hardware bring-up

Isolated subsystem sketches in `src/bringup/` verify one component at a time
(see [docs/bringup.md](docs/bringup.md)):

```bash
pio run -e bringup_board -t upload && pio device monitor -e bringup_board
pio run -e bringup_camera_sd -t upload && pio device monitor -e bringup_camera_sd
pio run -e bringup_oled -t upload && pio device monitor -e bringup_oled
pio run -e bringup_button -t upload && pio device monitor -e bringup_button
pio run -e bringup_wifi -t upload && pio device monitor -e bringup_wifi
```

## Tests

```bash
pio test -e native                                # host unit tests
python3 tools/check_version.py                    # validate firmware version/build
python3 tools/quest_lint.py --strict              # validate 366-prompt bank
python3 tools/build_web.py --check                # verify committed web assets
python3 -m pip install -r requirements-test.txt
python3 -m playwright install chromium
pytest tests/mock tests/ui -q --browser chromium  # API contract + browser UI tests
```

For real-device acceptance testing, see [docs/onboard-testing.md](docs/onboard-testing.md).

## Documentation

### Hardware & enclosure
- [docs/wiring.md](docs/wiring.md) — pin map, harness runs, battery/RTC hookup, and BOM
- [docs/bringup.md](docs/bringup.md) — isolated subsystem bring-up sketches and troubleshooting
- [docs/power.md](docs/power.md) — LiPo charging, PCF8523 RTC, deep sleep, and power budget
- [cad/quest_case_v6.scad](cad/quest_case_v6.scad) — Case v6 parametric OpenSCAD model ([renders](cad/renders/v6/final/), [STLs](cad/renders/v6/stl/), [retention notes](cad/retention-v6.md))

### Firmware, API & user manual
- [docs/quickstart/README.md](docs/quickstart/README.md) — 16-page printed quick-start booklet and assets
- [docs/api-sketch.md](docs/api-sketch.md) — onboard HTTP API specification
- [docs/sd_layout.md](docs/sd_layout.md) — microSD & LittleFS layout, sidecar JSON, and timestamps
- [docs/quest-scheduling.md](docs/quest-scheduling.md) — 366-prompt bank and deterministic seasonal scheduler
- [docs/time-sync.md](docs/time-sync.md) — boot-time NTP policy, RTC fallback, and verification
- [docs/ota.md](docs/ota.md) — self-hosted OTA firmware updates and release workflow
- [docs/onboard-testing.md](docs/onboard-testing.md) — mock, browser, and on-device test suites
- [PLAN.md](PLAN.md) — staged architecture & development roadmap
- [docs/onboard-plan.md](docs/onboard-plan.md) · [docs/sync-plan.md](docs/sync-plan.md) — onboard web app design and deferred vault plan
