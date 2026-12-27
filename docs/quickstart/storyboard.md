# Quest Camera quick start — 16-page storyboard

Status: **approved; asset pass 1 rendered. No layout yet.** This is the page
plan for the printed quick start. Facts, strings, and statuses come from
[`facts.md`](facts.md); if the two disagree, `facts.md` wins.

## The object

| Item | Value |
|---|---|
| Trim | A6 portrait, 105 × 148 mm |
| Extent | 16 pages including cover |
| Binding | Saddle stitch |
| Reading order | Eight spreads |
| Cover | 300 gsm uncoated |
| Interior | 120 gsm uncoated |

## Status vocabulary

| Status | Meaning |
|---|---|
| `locked` | Final copy or asset. |
| `provisional` | Placeholder; final case or firmware will change it. |
| `new` | Must be drawn, rendered, or captured. |
| `rendered` | Built in `assets/`; still needs placement or composition. |
| `pending` | Blocked on hardware, firmware, or the repository going public. |

## Spread map

```text
[1] COVER                          [2] START HERE
    [hero-front34]                     before you start: USB-C cable
    QUEST CAMERA                       not included
    One prompt a day.                  1 connect · 2 join · 3 open · 4 set up
    QUICK START / QC-01                in the box / inside the camera

[3] CONTROLS                       [4] POWER AND SLEEP
    front · rear · side                no switch
    six callouts                       state diagram
    one button, three gestures         charge · RTC · sleep

[5] FIRST START                    [6] DAILY QUEST
    camera is its own network          [OLED: Quest q005]
    AP name + password                 one prompt, one day
    192.168.4.1                        366 prompts · local midnight
    phone "no internet" note           small top view

[7] CAPTURE                        [8] FREE SHOOT
    wake · frame · press               [OLED: Free shoot]
    [OLED: Capturing...]               hold 2 s
    [OLED: Saved]                      no prompt · ends midnight
    no preview                         shutter close-up

[9] WEB PAGE                       [10] GALLERY
    available while awake              desktop + phone UI
    [OLED: Wi-Fi QR / URL]             stacks, captions, delete
    5-minute idle timeout              download all as ZIP
    questcam.local or IP               "Free shot" caption

[11] FILES                         [12] BATTERY, RTC, CARE
    /captures/ tree                    cutaway: five modules
    JPEG + JSON + index                power chart
    pull the card                      charge overnight · no coin cell
    32 GB FAT32                        printed PLA · not waterproof

[13] TROUBLESHOOTING               [14] SPECIFICATIONS
    symptom → try                      table
    blank screen · no internet         real numbers
    wrong date · dark photos           nominal weight and battery
    closed web page · dead battery     open-shutter clean

[15] THE BANK                      [16] BACK COVER
    366 prompts                        support URL + QR
    12 sample prompts                  serial + assembled by
    typographic grid                   fine print
    "the date does the choosing"       no app / no account / no cloud
```

## Figure plan

| Figure | Page | Subject | Asset | Status |
|---|---|---|---|---|
| Fig. 01 | 3 | Front / subject side | `assets/renders/front-clean.png` | `locked` |
| Fig. 02 | 3 | Rear controls | `assets/renders/back34-clean.png` | `locked` |
| Fig. 03 | 3 | Top / shutter wall | `assets/renders/side-right-clean.png` | `locked` |
| Fig. 04 | 4 | Sleep / wake / capture | vector state diagram | `rendered` |
| Fig. 05 | 4 | Power budget | vector bar chart | `rendered` |
| Fig. 06 | 5 | First connection | vector AP diagram | `rendered` |
| Fig. 07 | 6 | Daily quest screen | 128 × 64 screen art | `rendered` |
| Fig. 08 | 7 | Capture sequence | three screen states | `new` |
| Fig. 09 | 8 | Free shoot | screen art + shutter detail | `new` |
| Fig. 10 | 9 | Web page | screen art + UI | `new` |
| Fig. 11 | 10 | Gallery | `assets/figures/gallery-ui.png` | `rendered` |
| Fig. 12 | 11 | File tree | vector diagram | `rendered` |
| Fig. 13 | 12 | Inside the camera | `assets/figures/inside-callouts.png` | `rendered` |
| Fig. 14 | 14 | Specifications | `assets/renders/open-shutter-clean.png` or hero | `locked` |
| Fig. 15 | 15 | The bank | typographic grid | `new` |
| Fig. 16 | 16 | Support QR | QR code | `pending` |

## Page notes

### Page 1 — Cover

**Job:** identify the object and the promise. No feature list.

**Draft copy:**

> QUEST CAMERA
>
> One prompt a day.
>
> QUICK START
>
> QC-01

**Visual:** `assets/renders/hero-front34-clean.png`, large. Wordmark at top,
model line at the bottom. Let the object carry the page.

**Status:** hero render `locked`; wordmark `new`.

**Notes:** no cable mention on the cover. No “gag,” no feature bullets, no
“welcome.”

### Page 2 — Start here

**Job:** get the reader from box to first photo, and state what is missing.

**Draft copy:**

> **Before you start**
>
> You will need a USB-C cable. It is not in the box.
>
> 1. Connect the camera to power.
> 2. Join `QuestCam-XXXX`. The password is on the screen beside the QR code.
> 3. Scan the QR code or open `http://192.168.4.1/` and set the time zone.
>
> Then unplug. When the screen goes off, press the shutter to wake the camera.
> Press again to shoot.
>
> **In the box:** camera, 32 GB microSD card, Quick Start.
>
> **Not in the box:** USB-C cable.
>
> **Inside the camera:** XIAO ESP32-S3 Sense, 1100 mAh LiPo, PCF8523 RTC,
> 0.96 in OLED, microSD card.
>
> **Enclosure:** printed PLA.

**Visual:** three-step strip with line icons. Packing list at the bottom. The
“not in the box” block is visually equal to the “in the box” block. A small
exploded BOM line may sit under “inside the camera.”

**Status:** copy `locked`; icons `new`; box flat-lay optional.

**Notes:** the cable is the first action. Do not hide it in fine print.

### Page 3 — Controls

**Job:** name every external feature once and establish the callout language.

**Draft copy:**

> **Front.** The lens is fixed-focus. There is no flash.
>
> **Rear.** The screen shows the quest. It is not a preview.
>
> **Side.** Shutter. USB-C. microSD.
>
> One button. Three gestures.

**Visual:** three small views across the page — front, rear, right side — with
callouts 1–6. Fig. 01 front, Fig. 02 rear, Fig. 03 side.

**Status:** front `locked`; rear render `locked` (`back34-clean.png` /
`back34-lit.png`); side view `locked` (`side-right-clean.png`).

### Page 4 — Power and sleep

**Job:** explain the absence of a switch, the sleep model, charging, and the
RTC.

**Draft copy:**

> **There is no power switch.**
>
> The camera sleeps when it is idle. A press wakes it. After five minutes
> without input or a page request, it sleeps again. To put it to sleep sooner,
> hold the shutter for five seconds.
>
> Connect USB-C to charge. A full charge takes about twelve hours. The camera
> can run while it charges, and still sleeps after five minutes of inactivity.
> There is no external charge indicator.
>
> The RTC keeps the date and the day’s quest while the camera sleeps. There is
> no coin cell. If the battery is disconnected or fully drained, the clock
> stops. The next Wi-Fi connection or web page sets it.

**Visual:** Fig. 04 state diagram across the top two-thirds. States: Sleep,
Quest, Capture, Saved, Free shoot. Arrows: press, hold 2 s, hold 5 s, 5 min
idle, auto 2 s. Fig. 05 power chart in the lower third.

**Status:** state diagram `rendered`; power chart `rendered`; copy `locked`.

**Notes:** the diagram is the signature technical figure. Keep it flat, mono,
and readable at A6. No 3D here.

### Page 5 — First start

**Job:** get from a new camera to a configured camera without jargon.

**Draft copy:**

> 1. Connect USB-C.
> 2. Join `QuestCam-XXXX`. The password appears on the screen beside a QR code
>    for fifteen seconds (`questcam` followed by the same four characters as the
>    network name).
> 3. Scan the QR code or open `http://192.168.4.1/`.
> 4. Set the time zone. Add your home Wi-Fi.
> 5. Unplug. The camera sleeps after five minutes idle, or hold the shutter for
>    five seconds to sleep sooner. Press the shutter to wake it.
>
> If your phone says the network has no internet, stay connected. It is the
> camera.

**Visual:** Fig. 06 connection diagram: camera → its own Wi-Fi network → browser.
A phone frame shows the Wi-Fi join and the browser address. A small OLED mockup
shows the QR code for `http://192.168.4.1/` with `QuestCam-XXXX` and the
password beside it.

**Status:** diagram `rendered`; AP screen art `rendered`; copy `locked`.

**Notes:** do not mention `questcam.local` on this page. It cannot work until a
home network is saved. The AP is the first-run path.

### Page 6 — Daily quest

**Job:** explain the core premise and the midnight boundary.

**Draft copy:**

> **One prompt. One day.**
>
> The camera chooses one prompt from a bank of 366. It is the same prompt all
> day. It changes at local midnight.
>
> Photograph it as often as you like. Every photo today carries the same quest.
>
> Until a time zone is set, the camera uses UTC.

**Visual:** Fig. 07 full-width OLED mockup showing a two-line prompt:
`Quest q005` / `The space between` / `things`. A small `top34-clean.png` spot
shows the object in the corner.

**Status:** screen art `rendered`; `top34-clean.png` `locked`; copy `locked`.

**Notes:** use a prompt that wraps. The page is where the 21-character rule
becomes visible. Do not use a one-line prompt here.

### Page 7 — Capture

**Job:** teach the loop and set the no-preview expectation.

**Draft copy:**

> 1. Wake the camera. The quest appears.
> 2. Frame the prompt. The lens is fixed-focus. There is no preview.
> 3. Press the shutter. If the camera is still warming after wake, the screen
>    briefly shows `Warming up...`, then `Capturing...`, then `Saved`. Once
>    warmup has finished, the first press goes straight to `Capturing...`.
>
> Press again to retake. Nothing is overwritten.

**Visual:** Fig. 08 step strip: quest screen, `Warming up...` (only if the
shutter is pressed before warmup finishes), `Capturing...`, `Saved`. A small
front render marks the lens. The no-preview line gets a short callout.

**Status:** screen art `rendered`; front render `locked`; copy `locked`.

**Notes:** exact strings. `Saved` holds for two seconds. A press while busy is
ignored. If the card is missing, the screen shows `No SD card` /
`Insert & retry`.

### Page 8 — Free shoot

**Job:** explain the two-second hold and the no-prompt mode.

**Draft copy:**

> **Free shoot**
>
> Wake the camera. Hold the shutter for two seconds. The screen changes to
> `Free shoot`.
>
> Photos are saved without a prompt. Hold again to return to the quest.
>
> Free shoot ends at local midnight.

**Visual:** Fig. 09: free-shoot screen art, shutter close-up, and a small gesture
timeline: `0 s press · 2 s free shoot · 5 s deep sleep`.

**Status:** screen art `rendered`; shutter close-up `locked`
(`detail-shutter-clean.png`); copy `locked`.

**Notes:** free shoot survives sleep and reboot for the same day. The gallery
captions those photos `Free shot`. Holding past 2 s to 5 s reverts the toggle
and puts the camera straight to sleep so the previous mode stays intact.

### Page 9 — Web page

**Job:** explain how Wi-Fi and the local web page run while the camera is awake.

**Draft copy:**

> The web page is available whenever the camera is awake.
>
> If you saved a Wi-Fi network, the camera joins it automatically and leaves
> the quest on screen; type `QR` on serial to show a QR code for its IP address
> for ten seconds. Otherwise it opens `QuestCam-XXXX` and shows a QR code for
> `http://192.168.4.1/` with the network name and password.
>
> Join the same network. Scan the QR code or open `http://questcam.local/`.
> (For `QuestCam-XXXX`, scan the QR code or open `http://192.168.4.1/`.)
>
> Every page request resets the five-minute sleep timer. When the camera sleeps,
> Wi-Fi turns off. Press the shutter to wake it again.

**Visual:** Fig. 10: gesture timeline across the top, OLED art showing the
connection QR code, and a phone/browser frame.

**Status:** screen art `rendered`; timeline `rendered`; copy `locked`.

**Notes:** keep the IP visible; `questcam.local` is a convenience (Apple and
Windows), not the only path. On Android, use the IP address.

### Page 10 — Gallery

**Job:** show where the photos go and what can be done with them.

**Draft copy:**

> The Gallery groups photos by local day and quest. Two or more from the same
> day and quest form a stack.
>
> Tap a thumbnail to open it. Delete the misses. Download all as a ZIP.
>
> Free shots are captioned `Free shot`.

**Visual:** Fig. 11: desktop screenshot and phone screenshot, side by side. Show
one stack with a count badge and one lone thumbnail.

**Status:** screenshots `rendered` (`assets/figures/gallery-ui.png`).

**Notes:** black and white, system light/dark. No cloud icon, no account badge,
no sync spinner. The page is local. Regenerate with
`tools/render_gallery_ui.py`.

### Page 11 — Files

**Job:** prove that the card is the product and that nothing is proprietary.

**Draft copy:**

> Photos are plain files on a 32 GB FAT32 card.
>
> `/captures/capture_YYYYMMDD_NNNNNN.jpg`
> `/captures/capture_YYYYMMDD_NNNNNN.json`
> `/captures/index.jsonl`
>
> The sidecar records the prompt and the time. The card is readable on any
> computer.
>
> Pull the card while the camera is asleep. It mounts the card when it wakes,
> and retries on capture if inserted while awake.
>
> The card is removable. The battery is not.

**Visual:** Fig. 12: vector file tree with a card icon. Keep filenames in mono.

**Status:** diagram `rendered`; copy `locked`.

**Notes:** 32 GB holds roughly 400k–800k VGA photos. A year of daily shooting
uses a small fraction of the card. Do not print a precise photo count.

### Page 12 — Battery, RTC, care

**Job:** show the five modules and explain charging, timekeeping, and care.

**Draft copy:**

> **Inside**
>
> XIAO ESP32-S3 Sense. 1100 mAh LiPo. PCF8523 RTC. 0.96 in OLED. microSD.
>
> Charge overnight. There is no external indicator. There is no coin cell; the
> main battery keeps time.
>
> The case is printed PLA. It is not waterproof. Do not leave the camera in a
> hot car. Do not puncture, crush, or heat the battery.
>
> Battery service: return to the assembler.

**Visual:** Fig. 13: the open-tray cutaway with five numbered callouts. A small
power chart from page 4 may repeat here, or the chart can live only here and
page 4 keeps the state diagram.

**Status:** `assets/figures/inside-callouts.png` `rendered` (from
`open-rtc-clean.png`); power chart `rendered`.

**Notes:** this is the only page that shows the inside. Keep it special. No
wiring diagram, no pin labels, no serial commands.

### Page 13 — Troubleshooting

**Job:** solve the likely failures without a support call.

**Draft copy:**

| Symptom | Try |
|---|---|
| The screen is blank. | Charge for 30 minutes. Press the shutter. |
| My phone says the network has no internet. | Stay connected. It is the camera. |
| `questcam.local` does not open. | Type `QR` on serial and scan the connection QR code, or read the IP from serial `STATUS`. |
| The date or quest is wrong. | Wake the camera on Wi-Fi, or open the web page and set the time zone. |
| The screen says `No SD card`. | Insert or reseat the card, then press the shutter again. |
| Photos are missing from the gallery. | Reseat the card. Let the camera sleep, then wake it. Settings → rebuild index. |
| Photos are dark. | There is no flash. Use daylight. |
| The web page stopped loading. | The camera went to sleep after five minutes idle. Press the shutter to wake it. |
| The camera will not wake. | Charge it. Try USB power. |

**Visual:** a clean table, one icon per row at most. No screenshots.

**Status:** copy `locked`.

**Notes:** order by likelihood, not by subsystem. No serial commands. No “contact
support” until the back cover.

### Page 14 — Specifications

**Job:** state the real numbers and let the primitiveness show.

**Draft copy:** the specification table from `facts.md`, with the battery and
weight marked nominal in the fine print.

**Visual:** Fig. 14: `assets/renders/open-shutter-clean.png` or a hero crop,
plus the table.

**Status:** capture, storage, dimensions, display `locked`; weight and battery
`nominal`; case image `locked` (Case v6 is final).

**Notes:** do not explain why the capture is 640 × 480. State it. Include a
compact “Not present” line: preview, flash, power switch, external charge
indicator, coin cell, USB-C cable. Do not add fake certifications or regulatory
marks.

### Page 15 — The bank

**Job:** make the 366 prompts feel authored, not generated.

**Draft copy:**

> 366 prompts. One for every day, plus a spare for leap day.
>
> The bank is fixed. The camera chooses by date, not at random. Two cameras on
> the same local day agree.
>
> Some are seasonal. The date does the choosing.

**Visual:** Fig. 15: a typographic grid of 12 prompts in mono, with a large
`366` numeral. No product render.

**Status:** copy `locked`; prompts from `data/quests/quests.json`; grid `new`.

**Notes:** use real prompts. Do not invent or rewrite them. Keep the grid quiet.

### Page 16 — Back cover

**Job:** support, serial, fine print, close.

**Draft copy:**

> **Support**
>
> Source, firmware, and issues:
> `github.com/Charlemagne44/quest_cam`
>
> [ QR code, 24 mm ]
>
> Assembled by: ______________________
> Serial: QC-01-__________
>
> Doc. QC-QS-001 · Rev A · December 2026
>
> Quest completion is self-reported. The camera does not evaluate your
> photographs. It records the prompt, the time, and the file.
>
> The case is not waterproof. Do not leave the camera in a hot car. Do not
> puncture, crush, or heat the battery. Charge at room temperature.
>
> Specifications are nominal. No app. No account. No cloud.

**Visual:** QR at 24 mm, 4-module quiet zone, black on paper. URL in text under
the QR. A thin copper rule. Lots of paper.

**Status:** URL `locked`; QR `pending` until the repository is public; serial and
assembled-by `locked`; warranty `pending` and omitted until confirmed.

**Notes:** generate the QR last and test it at 20 mm with two phones. A QR to a
private repository is a 404 with a nice cover.

## Asset plan

### Use as-is (Case v6 — final)

| Asset | Use |
|---|---|
| `assets/renders/hero-front34-clean.png` | Cover, side detail |
| `assets/renders/front-clean.png` | Front control figure |
| `assets/renders/top34-clean.png` | Top spot, page 6 |
| `assets/renders/back34-clean.png` | Rear control figure, page 3 |
| `assets/renders/back34-lit.png` | Lit-screen rear composite (`quest-q005`) |
| `assets/renders/side-right-clean.png` | Right side-wall close-up (`+X`), page 3 |
| `assets/renders/open-rtc-clean.png` | Inside cutaway, page 12 |
| `assets/renders/open-shutter-clean.png` | Specifications, page 14 |
| `assets/renders/detail-rtc-clean.png` | Detail crop if useful |
| `assets/renders/detail-shutter-clean.png` | Shutter detail / side reference |

### Do not use

| Asset | Why |
|---|---|
| `cad/renders/v5/final/*` | v5 has the screw-and-skirt closure, not the final case |
| `cad/renders/v4/component_coupons/*` | Fit coupons, not product photography |

### Rendered — asset pass 1

| Asset | File | Notes |
|---|---|---|
| Render plates | `assets/renders/*.png` | Caption-free crops from final Case v6 |
| Screen states | `assets/screens/*.png` | 12 states at 8×, exact 5 × 7 font |
| Screen sheet | `assets/screens/screen-sheet.png` | Review sheet, not print |
| State diagram | `assets/figures/state-diagram.png` | Sleep / wake / capture |
| Gesture timeline | `assets/figures/gesture-timeline.png` | Press, 2 s, 5 s |
| File tree | `assets/figures/file-tree.png` | `/captures/` and sidecars |
| Power chart | `assets/figures/power-chart.png` | Log-scale current draw |
| First connection | `assets/figures/first-connection.png` | Camera AP → phone → browser |
| Inside callouts | `assets/figures/inside-callouts.png` | Five modules, copper leaders |
| Gallery UI | `assets/figures/gallery-ui.png` | Desktop + phone × light + dark |

### Still needed

| Asset | Notes |
|---|---|
| The bank grid | 12 real prompts |
| Wordmark | Cover and back cover |
| Box flat-lay | Optional; after the box exists |

## Production order

1. Approve this storyboard and the fact sheet. **Done.**
2. Draw the screen art and the state, gesture, connection, file-tree, and power
   figures. **Done — asset pass 1.**
3. Composite the lit-screen rear render, side-wall close-up, and inside
   callouts from Case v6. **Done.**
4. Capture the web UI at desktop and phone widths. **Done — Gallery Fig. 11.**
5. Lay out the 16 pages.
6. Print one physical proof; test the QR; check the screen art at 100%.

## Review checklist

- [ ] Every page has one job.
- [ ] Every claim appears in `facts.md`.
- [ ] Every screen string matches the firmware.
- [ ] Every case render matches final Case v6.
- [ ] The AP password rule (`questcamXXXX`) and 15-second display note are clear.
- [ ] The 5-second hold puts the camera to sleep without leaving free shoot toggled.
- [ ] No v5 external render appears.
- [ ] No left/right reference appears without a callout.
- [ ] The 21-character screen rule is visible on page 6.
- [ ] “Not in the box: USB-C cable” is not hidden.
- [ ] The QR resolves and is tested on paper.
- [ ] The proof is checked at 100%, not just on screen.
