---
page: 12
title: "Battery, RTC, care"
spread: "6 (left)"
doc: QC-QS-001
rev: A
model: QC-01
trim: "105 x 148 mm (A6 portrait)"
status: "ready"
assets: ["../assets/figures/inside-callouts.png"]
---

# Battery, RTC, care

![Cutaway view of the open Quest Camera case with five numbered callouts](../assets/figures/inside-callouts.png)

*Fig. 13 — Inside the camera. Five modules, one printed case.*

## Inside

1. XIAO ESP32-S3 Sense
2. 1100 mAh LiPo
3. PCF8523 RTC
4. 0.96 in OLED
5. microSD card

## Charging and clock

Charge overnight with a USB-C cable. A full charge takes 10–12 hours. There is no external charge indicator.

There is no coin cell. The main battery keeps time while the camera sleeps. If the battery is disconnected or fully drained, the clock stops. The next Wi-Fi connection or web page sets it.

## Care

The case is printed PLA. It is not waterproof. Do not leave the camera in a hot car. Do not puncture, crush, or heat the battery. Charge at room temperature.

The battery and enclosure are not user-serviceable. Battery service: return to the assembler.

<!-- Layout notes: A6 portrait (105 × 148 mm), 3 mm bleed, 5 mm safe area, 6 mm gutter, 120 gsm uncoated on paper (#F4EFE4), left-hand page. Place Fig. 13 (`inside-callouts.png`, Case v6 open-tray cutaway, copper #B87333 leaders) across the upper half on the paper ground (no gradient). Set headings and body in IBM Plex Sans (ink #262C2B; 100K for small text) and the five-item numbered module key in IBM Plex Mono (two-column compact block if needed to keep generous paper margin). Separate the service note at the foot with a subtle 0.5 pt copper rule. This is the only interior view in the guide; do not add a wiring diagram, pin labels, or serial commands. -->
