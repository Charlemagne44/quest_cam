---
page: 7
title: "Capture"
spread: "3 (right)"
doc: QC-QS-001
rev: A
model: QC-01
trim: "105 x 148 mm (A6 portrait)"
status: "ready"
assets: ["../assets/screens/quest-q001.png", "../assets/screens/warming-up.png", "../assets/screens/capturing.png", "../assets/screens/saved.png", "../assets/renders/front-clean.png"]
---

# Capture

| | | | |
|---|---|---|---|
| ![Quest q001 screen](../assets/screens/quest-q001.png) | ![Warming up screen](../assets/screens/warming-up.png) | ![Capturing screen](../assets/screens/capturing.png) | ![Saved screen](../assets/screens/saved.png) |
| `Quest q001` | `Warming up...` | `Capturing...` | `Saved` |

*Fig. 08 — Capture sequence. `Warming up...` appears only if the shutter is pressed before the camera has finished warming after wake; subsequent captures while awake skip it.*

1. Wake the camera. Press the shutter once; a press from sleep only wakes and does not capture. The quest appears.
2. Frame the prompt. The lens is fixed-focus.
3. Press the shutter. If the camera is still warming after wake, the screen briefly shows `Warming up...`, then `Capturing...`, then `Saved`. Once warmup has finished, the first press goes straight to `Capturing...`.

> There is no preview.

`Saved` holds for two seconds, then the quest returns. Shutter presses while busy—during `Warming up...`, `Capturing...`, or `Saved`—are ignored.

Press again to retake. Nothing is overwritten.

If the microSD card is missing, the screen shows `No SD card` / `Insert & retry`.

![Front of Quest Camera QC-01](../assets/renders/front-clean.png)

*Fixed-focus lens, callout 1 (see Fig. 01, page 3).*

<!-- Layout notes: A6 portrait (105 × 148 mm), 3 mm bleed, 5 mm safe area, 6 mm gutter, 120 gsm uncoated on paper (#F4EFE4), ink (#262C2B; 100K for small text), IBM Plex Sans for headings/body/captions, IBM Plex Mono for screen strings and callouts. Set Fig. 08 as a tight horizontal four-screen strip across the top using the exact 1-bit 128 × 64 (8× master) screen art scaled by a whole multiple with nearest-neighbor. Style "There is no preview." as a short standalone callout (subtle copper #B87333 rule, 0.5 pt). Place `front-clean.png` (locked, Case v6) as a small corner lens spot with a 7 pt copper callout circle (1) marking the lens. -->
