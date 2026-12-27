# Quest Camera quick start — fact sheet

Status: **approved for layout; not print-ready.** This is the single source of
truth for the printed quick start. Do not put a value into layout unless it
appears here.

Status vocabulary:

| Status | Meaning |
|---|---|
| `locked` | Confirmed. Safe to set in type. |
| `nominal` | Plausible target value. Printed as fact, but not measured. |
| `pending` | Must be confirmed or implemented before print. |
| `provisional` | Existing asset or rendering that the final design will replace. |

Companion: [`storyboard.md`](storyboard.md).

## 1. Document identity

| Field | Value |
|---|---|
| Title | Quest Camera — Quick Start |
| Model | QC-01 |
| Document | QC-QS-001 |
| Revision | A |
| Date | December 2026 |
| Format | A6 portrait, 16 pages including cover, saddle-stitched |
| Audience | Recipient of an assembled camera; no developer knowledge assumed |
| Voice | Straight-faced product documentation; no jokes in the instructions |
| Source of truth | This file |

The guide describes the **current always-on deep-sleep firmware** (battery +
PCF8523 RTC + shutter wake + 5-minute idle timeout). Features marked `pending`
must be confirmed before print.

## 2. Product summary

Quest Camera is a daily-quest camera. It shows one photographic prompt on a
0.96 in OLED. A press of the shutter saves a JPEG to a removable microSD card,
paired with the prompt and a timestamp. There is no preview, no app, no account,
and no cloud. The camera sleeps when idle; the shutter wakes it. While awake,
the camera runs Wi-Fi and serves a local web page for setup, the gallery,
Wi-Fi, and the clock.

## 3. Box and hardware

### In the box

| Quantity | Item | Status |
|---:|---|---|
| 1 | Quest Camera, assembled | `locked` |
| 1 | 32 GB microSD card, FAT32, installed | `locked` |
| 1 | Quick Start (this document) | `locked` |

### Not in the box

| Quantity | Item | Note |
|---:|---|---|
| 1 | USB-C cable | Required for charging and initial setup. |

### Inside the camera

| Quantity | Module | Status |
|---:|---|---|
| 1 | Seeed Studio XIAO ESP32-S3 Sense | `locked` |
| 1 | EEMB LP603449-PCM LiPo, 1100 mAh, 3.7 V | `locked` |
| 1 | PCF8523 real-time clock breakout, 0x68 | `locked` |
| 1 | 0.96 in SSD1306 OLED, 128 × 64, I2C 0x3C | `locked` |
| 1 | microSD card, 32 GB, FAT32 | `locked` |

The five modules and the printed enclosure are assembled into one camera. The
guide should not include an assembly chapter. The battery and enclosure are not
user-serviceable.

## 4. Physical

| Property | Value | Status |
|---|---|---|
| Envelope | 69 × 64 × 31.2 mm (W × H × D) | `locked` |
| Weight | 94 g | `nominal` |
| Enclosure | Printed PLA | `locked` |
| Finish | Bone body, ink bezel, copper accent (render finish) | `provisional` |
| OLED window | Portrait cutout (`16.5 × 23.5 mm`; `10.86 × 21.74 mm` active area), Case v6 | `locked` |
| Case closure | Through-wall snap hooks | `locked` |
| Water resistance | None | `locked` |

Case v6 (`cad/quest_case_v6.scad`) is the final enclosure design. Its renders
and CAD models (`cad/renders/v6/`) are used directly for product plates and
diagrams.

### External features

| View | Feature | Callout |
|---|---|---|
| Front | Fixed-focus lens, upper right as photographed (shutter on top) | 1 |
| Front | Copper front badge | 2 |
| Rear | OLED window | 3 |
| Top (+X wall) | Shutter | 4 |
| Top (+X wall) | USB-C | 5 |
| Top (+X wall) | microSD slot | 6 |

Use callouts for every left/right reference. “Front-right” reverses when the
reader turns the camera around.

### Deliberately absent

These are product facts, not omissions. They may appear in specifications and
captions, but never as an apology.

- No preview screen. The OLED shows the prompt and status.
- No flash.
- No power switch. Sleep is off. (An internal inline slide switch on `BAT+` is
  used during assembly and stays sealed inside.)
- No external charge indicator.
- No coin cell for the RTC.
- No USB-C cable in the box.
- No app, account, subscription, or cloud service.

## 5. Electronics

| Subsystem | Detail | Status |
|---|---|---|
| Compute | XIAO ESP32-S3 Sense | `locked` |
| Camera | OV2640, 2 MP sensor, fixed focus | `locked` |
| Capture | 640 × 480 JPEG, quality 12; QVGA fallback without PSRAM | `locked` |
| Display | SSD1306, 128 × 64, monochrome, I2C 0x3C | `locked` |
| Display font | Adafruit GFX 5 × 7, text size 1 | `locked` |
| RTC | PCF8523, I2C 0x68, no coin cell | `locked` |
| Storage | microSD, FAT32, 32 GB | `locked` |
| Battery | 1100 mAh LiPo, 3.7 V, JST-PHR-02 | `locked` |
| Charger | XIAO onboard SGM40567, 4.2 V, ~110 mA | `locked` |
| USB | USB-C, 5 V input; charge and data | `locked` |
| Input | One tactile shutter on D0/GPIO1, active low | `locked` |
| Wi-Fi | 2.4 GHz; hostname `questcam` | `locked` |
| Access point | SSID `QuestCam-XXXX`; password `questcamXXXX`; IP `192.168.4.1` | `locked` |
| External LED | None | `locked` |

### Printed specification table

This is the table for page 14. Do not re-typeset values from other sections.

| Specification | Value | Status |
|---|---|---|
| Model | QC-01 | `locked` |
| Camera | OV2640, fixed focus, 640 × 480 JPEG | `locked` |
| Display | 0.96 in OLED, 128 × 64, monochrome | `locked` |
| Input | one button | `locked` |
| Storage | 32 GB microSD, FAT32, removable | `locked` |
| Network | 2.4 GHz Wi-Fi; up to 10 saved networks | `locked` |
| Power | 3.7 V, 1100 mAh LiPo; USB-C | `locked` |
| Charge time | 10–12 hours | `locked` |
| Battery life | up to 10 days daily use; up to 14 days standby | `nominal` |
| Timekeeping | PCF8523 RTC; main-battery backed; no coin cell | `locked` |
| Enclosure | printed PLA, 69 × 64 × 31.2 mm | `locked` |
| Weight | 94 g | `nominal` |
| Environment | indoor, dry; not waterproof | `locked` |
| Documentation | QC-QS-001, Rev A | `locked` |

## 6. Power and sleep

| Behavior | Value | Status |
|---|---|---|
| Off state | Deep sleep; no external power switch | `locked` |
| Wake source | Shutter press (or USB power-on) | `locked` |
| Manual sleep | Hold shutter 5 s | `locked` |
| Idle timeout | 5 min with no shutter, web, or serial activity (`QC_IDLE_TIMEOUT_MS`) | `locked` |
| USB present | Charges and powers the camera; still follows the 5 min idle timeout | `locked` |
| Charge time | 10–12 hours for a full charge | `locked` |
| Charge indication | None externally | `locked` |
| Battery life, daily use | Up to 10 days | `nominal` |
| Battery life, standby | Up to 14 days | `nominal` |
| Low-battery cutoff | Hardware PCM only; no OLED warning in current firmware | `locked` |
| Post-capture sleep current | ≤3 mA acceptance gate | `pending` |
| RTC backup | Main battery; no coin cell | `locked` |
| Time after battery disconnect | Lost; next Wi-Fi connection (NTP) or web page sets it | `locked` |

Power chart values:

| State | Current |
|---|---:|
| Deep sleep, target | 1–3 mA |
| Awake, OLED on, Wi-Fi off | 50–80 mA |
| Awake, Wi-Fi on | 100–140 mA |
| Capture peak | ~400 mA |

Nominal values may be printed in the gift edition. They are target-based. The
post-capture sleep measurement is the one number that can invalidate them and
force a reprint. If sleep current is ~20 mA, the camera is a two-day camera and
the battery line must change.

## 7. Interaction model

| Gesture | Threshold | Result | Status |
|---|---:|---|---|
| Press | <2 s | Wake to quest if asleep; capture if awake | `locked` |
| Hold | 2 s | Toggle free shoot | `locked` |
| Hold | 5 s | Enter deep sleep (reverts the 2 s free-shoot toggle so mode stays intact) | `locked` |
| Idle | 5 min | Display off, Wi-Fi off, then deep sleep | `locked` |

Rules:

- A press from sleep **only wakes**. It does not capture. The next press is a
  full gesture.
- Holding for 2 s toggles free shoot. Continuing to hold through 5 s reverts
  that toggle and enters deep sleep immediately, so the next wake keeps the
  previous mode.
- After wake, the camera starts warming as soon as the quest is on screen.
  A shutter press once warmup has finished goes straight to `Capturing...`.
  If the shutter is pressed while warmup is still running, the screen shows
  `Warming up...` before `Capturing...`. Subsequent captures while awake skip
  warmup.
- A press during capture or the two-second “Saved” notice is ignored.
- Free shoot persists across sleep and reboot for the same local day.
- While awake, Wi-Fi and the web page start automatically. Every shutter press,
  HTTP request, or serial input resets the 5-minute idle timer.

## 8. Screen content

The display is a 128 × 64 OLED mounted behind the portrait window of Case v6.
Firmware currently draws in 128 × 64 with no rotation (`21` characters per line,
using the 5 × 7 pixel font at 1×. Title at `y = 0`; body lines start at `y = 10`,
10 px line height. Status screens use `y = 16` and `y = 32` and do not wrap; keep
each status line to 21 characters. The wrapper allows up to six body lines; with
a title, keep prompts to five lines or fewer.

```text
128 px
+--------------------------------------------------------------+
| Quest q005                                                   |  y 0
| The space between                                            |  y10
| things                                                       |  y20
|                                                              |
+--------------------------------------------------------------+
 21 chars per line · 5 x 7 font · 10 px line height
```

### Final screen strings

| State | Line 1 | Line 2 | Status |
|---|---|---|---|
| Quest | `Quest q001` | Prompt, wrapped | `locked` |
| Warming up | `Warming up...` | Quest id, or `Free shot` | `locked` |
| Capturing | `Capturing...` | Quest id, or `Free shot` | `locked` |
| Saved | `Saved` | Quest id, or `Free shot` | `locked` |
| No SD card | `No SD card` | `Insert & retry` | `locked` |
| Capture failed | `Capture failed` | `Try again` | `locked` |
| Free shoot | `Free shoot` | `No prompt. Hold the button for the quest.` | `locked` |
| Wi-Fi QR | QR for `http://<ip>/` | Centered on white (10 s; serial `QR` or later reconnect) | `locked` |
| Access point QR | QR for `http://192.168.4.1/` | `SSID` / `QuestCam-XXXX`, `Pass` / `questcamXXXX` beside it (15 s notice) | `locked` |
| Sleep | Display off | — | `locked` |

`Warming up...` appears only if the shutter is pressed before the camera has
finished warming after wake or boot. `Saved` holds for two seconds, then the
quest returns. A shutter press during `Warming up...`, `Capturing...`, or
`Saved` is ignored.

When the camera joins a saved Wi-Fi network at startup, the quest stays on
screen. Serial `QR` (or a later connection transition) shows a dark-on-light QR
code for `http://<ip>/` for 10 seconds. When the camera opens its access point, a
QR code for `http://192.168.4.1/` appears for 15 seconds with `QuestCam-XXXX`
and `questcamXXXX` beside it; the password is always `questcam` followed by the
same four hex characters as the network name. Serial `QR` re-displays the
current connection QR.

### Screen art rules

- Draw at exact 128 × 64 pixels, 1-bit, no anti-aliasing.
- Use the 5 × 7 pixel font, not IBM Plex.
- Enlarge by whole multiples with nearest-neighbor. The current print masters
  are 8× (1024 × 512).
- Place the art in the active area of the window, not edge-to-edge across the
  larger module glass.
- Show the real prompt text, not placeholder lorem ipsum.

## 9. Quest model

| Behavior | Detail | Status |
|---|---|---|
| Bank size | 366 prompts: 365 days plus one leap-day spare | `locked` |
| Selection | Date-based, deterministic; same prompt all day | `locked` |
| Rollover | Local midnight in the configured time zone | `locked` |
| Default zone | UTC until a zone is set | `locked` |
| Retakes | Unlimited; every photo that day carries the quest | `locked` |
| Free shoot | No quest tag; persists for the day; ends at local midnight | `locked` |
| Gallery caption for free shots | `Free shot` | `locked` |
| Seasonal bias | About one day in three; placement only, never content | `locked` |

Good sample prompts for the guide:

- `q001` — Find a strong shadow (one line)
- `q005` — The space between things (wraps to two lines)
- `q002` — Something out of place (one line)

## 10. Files

```text
/captures/
  capture_YYYYMMDD_NNNNNN.jpg
  capture_YYYYMMDD_NNNNNN.json
  index.jsonl
```

| Item | Detail | Status |
|---|---|---|
| JPEG | 640 × 480, quality 12, EXIF orientation written | `locked` |
| Sidecar | JSON with `quest_id`, `prompt`, `captured_at`, `image`, `time_source`, `bytes` | `locked` |
| Index | `index.jsonl`, one object per line, oldest first | `locked` |
| Card format | FAT32, readable on any computer | `locked` |
| Capacity | 32 GB; roughly 400k–800k VGA photos at 40–80 KB each | `locked` |
| Removability | Card removable; pull it while the camera is asleep. It mounts on wake and retries on capture if inserted while awake. Battery not user-serviceable. | `locked` |

A year of daily shooting uses a small fraction of the card. The sidecar is plain
JSON; no proprietary catalog is required.

## 11. Web UI

| Item | Detail | Status |
|---|---|---|
| Hostname | `http://questcam.local/` | `locked` |
| Address fallback | IP encoded in the OLED connection QR (and serial `STATUS`) | `locked` |
| Access-point URL | `http://192.168.4.1/` | `locked` |
| Tabs | Quest, Gallery, Wi-Fi, Settings | `locked` |
| Gallery | Thumbnails with prompt and time; delete; download-all ZIP; lightbox | `locked` |
| Grouping | By local day and quest; 2+ photos form a stack | `locked` |
| Wi-Fi | Add, reorder, remove, scan; up to 10 saved profiles | `locked` |
| Settings | Clock, card stats, rebuild index | `locked` |
| Theme | Black and white; follows system light/dark | `locked` |
| Transport | HTTP only; no HTTPS | `locked` |
| Availability | Available whenever the camera is awake; each HTTP request resets the 5 min idle timeout | `locked` |

First-run and connection notes:

- With saved networks, the camera scans all channels and joins the strongest
  matching access point. On a normal startup it leaves the quest on screen;
  type `QR` on serial (or wait for a later reconnect) to show a QR code for
  `http://<ip>/` for 10 seconds.
- With no saved network (or if none can be reached), the camera opens
  `QuestCam-XXXX` and shows a QR code for `http://192.168.4.1/` with the
  network name and password (`questcamXXXX`) beside it for 15 seconds. If it
  disappears before you read it, note that the password is `questcam` followed
  by the four characters after `QuestCam-`.
- Phones may warn that the network has no internet. The reader must stay
  connected; the camera is the network.
- `questcam.local` works on Apple platforms and Windows. On Android, scan the
  connection QR code (or read the IP from serial `STATUS`).

## 12. Copy rules

- Second person, imperative. One action per numbered step.
- Calm, specific, unimpressed. No exclamation marks.
- Never use “simply,” “just,” or “easy.”
- Say “the camera,” not “the device.”
- Numerals and units: `69 × 64 × 31.2 mm`, `32 GB`, `1100 mAh`, `10–12 hours`.
- Screen strings in monospace, exact case, never paraphrased.
- Every left/right reference needs a callout or an image reference.
- No claim that is not in this file.
- No fake CE, FCC, or other regulatory marks.
- The joke is never in the instructions. It is in the facts.
- Avoid “prototype,” “dev board,” “gag,” and “firmware” in user copy. “Firmware”
  is allowed in the back-cover support line.
- Exact lines to preserve:
  - `No app. No account. No cloud.`
  - `There is no power switch.`
  - `There is no external charge indicator.`
  - `There is no preview.`
  - `The camera does not evaluate your photographs.`
  - `Quest completion is self-reported.`

## 13. Visual rules

### Palette

| Name | Hex | Source | Use |
|---|---|---|---|
| Bone | `#DCD3C2` | body material in `render_zbuf_v6.cjs` | large fields, rules |
| Ink | `#262C2B` | bezel material | text, dark panels |
| Copper | `#B87333` | accent material | callouts, small marks |
| Shutter | `#D9642C` | shutter material | gesture diagrams only |
| Sense green | `#1B3A2D` | PCB material | cutaways only |
| Lens navy | `#0B1421` | lens glass | small accents |
| Paper | `#F4EFE4` | art direction | page background |

### Type

| Role | Face | Use |
|---|---|---|
| Display / body | IBM Plex Sans | headings, instructions, captions |
| Pull quotes | IBM Plex Serif (optional) | one or two short statements; fall back to Plex Sans |
| Labels / data | IBM Plex Mono | callouts, filenames, screen strings, serial |

The render captions already use IBM Plex Sans. Keep the document in the same
family.

### Figures

- Vector/HTML diagram plates use a technical white/black base (`#FFFFFF` paper,
  ink `#262C2B`, cool gray rules `#D4D4D4` / muted `#6B6B6B`), not print Paper
  beige. Keep Copper / Shutter accents. Sources live under `assets/src/`.
- Product CAD renders sit on the print paper color, not a studio gradient.
- No baked-in render captions. Crop or re-render clean plates.
- Copper leader lines, 0.5 pt; numbered circles, 7 pt; labels, 7 pt mono.
- Caption form: `Fig. 04 — Inside the camera. Five modules, one printed case.`
- Every figure needs a caption and a page reference if it is reused.
- Do not use v5 external renders: v5 has the screw-and-skirt closure. Use Case
  v6 only (final enclosure).
- Do not use the component coupon renders as beauty shots. They are fit coupons.
- No stock photography. All product images come from CAD, except the optional
  box flat-lay.
- No fake UI. Screen art is drawn from the exact 128 × 64 strings.

## 14. Print specification

| Item | Value |
|---|---|
| Trim | A6 portrait, 105 × 148 mm |
| Extent | 16 pages including cover |
| Binding | Saddle stitch, two staples |
| Cover | 300 gsm uncoated, 4/4 |
| Interior | 120 gsm uncoated, 4/4 |
| Bleed | 3 mm |
| Safe area | 5 mm |
| Gutter | 6 mm |
| Color | CMYK; 100K for small text |
| Images | 300 dpi minimum; fonts embedded |
| Finish | No lamination |
| Proof | One physical proof at 100%; QR tested at 20 mm |

The guide and the box should share the same wordmark, hero render, document
number, and revision.

## 15. Support and back cover

| Item | Value | Status |
|---|---|---|
| Support URL | `github.com/Charlemagne44/quest_cam` | `locked` |
| QR | 24 mm, 4-module quiet zone, black on paper | `pending` |
| QR timing | Generate after the repository is public; test two phones | `pending` |
| Serial | `QC-01-______`, handwritten | `locked` |
| Assembled by | Handwritten line | `locked` |
| Document line | `QC-QS-001 · Rev A · December 2026` | `locked` |
| Warranty | TBD; do not print until confirmed | `pending` |

Back-cover fine print:

> Quest completion is self-reported. The camera does not evaluate your
> photographs. It records the prompt, the time, and the file.
>
> The case is not waterproof. Do not leave the camera in a hot car. Do not
> puncture, crush, or heat the battery. Charge at room temperature.
>
> Specifications are nominal. No app. No account. No cloud.

## 16. Print gates

| Gate | Blocks | Action |
|---|---|---|
| QR and repository public | Page 16 | Publish repo; generate and test QR |

## Nominal values and reprint risks

| Item | Value | Action |
|---|---|---|
| Post-capture sleep current | ≤3 mA target | Measure; reprint if it lands near 20 mA |
| Weight | 94 g | Weigh the build; reprint if the number matters |
| Warranty | TBD | Confirm or leave omitted |

## 17. Source references

| Source | Verifies |
|---|---|
| [`README.md`](../../README.md) | Product summary, web UI, gestures, serial commands |
| [`docs/power.md`](../power.md) | Battery, RTC, charge, sleep, session policy |
| [`docs/wiring.md`](../wiring.md) | Pin map and hardware build |
| [`docs/sd_layout.md`](../sd_layout.md) | Paths, sidecar schema, index |
| [`docs/api-sketch.md`](../api-sketch.md) | Web UI contract and status fields |
| [`docs/quest-scheduling.md`](../quest-scheduling.md) | 366-prompt bank and daily selection |
| [`docs/onboard-plan.md`](../onboard-plan.md) | Web UI, capacity, serving rules |
| [`cad/quest_case_v6.scad`](../../cad/quest_case_v6.scad) | Case envelope and openings |
| [`src/display_view.cpp`](../../src/display_view.cpp) | Screen layout and strings |
| [`include/text_wrap.h`](../../include/text_wrap.h) | 21 characters, 6 lines |
| [`src/network_manager.cpp`](../../src/network_manager.cpp) | AP SSID, password, IP |
| [`src/capture_service.cpp`](../../src/capture_service.cpp) | VGA JPEG, quality |
| [`data/quests/quests.json`](../../data/quests/quests.json) | Prompt text |
| [`cad/renders/v6/final`](../../cad/renders/v6/final) | Current renders |
| [`docs/quickstart/assets/README.md`](assets/README.md) | Screen art and diagram generation |
| [`tools/render_quickstart.py`](../../tools/render_quickstart.py) | Asset renderer |
