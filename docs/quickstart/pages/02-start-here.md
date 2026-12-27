---
page: 2
title: "Start here"
spread: "1 (left)"
doc: QC-QS-001
rev: A
model: QC-01
trim: "105 x 148 mm (A6 portrait)"
status: "ready"
assets: []
---

# Start here

## Before you start

You need a USB-C cable. If it is not in the box. It is required for charging and initial setup.

## Setup

1. Connect the camera to USB-C power.
2. Join `QuestCam-XXXX`. The network name and password (`questcamXXXX`) appear beside a QR code on the screen for 15 s. The password is `questcam` followed by the four characters after `QuestCam-`.
3. Scan the QR code or open `http://192.168.4.1/`.
4. Set the time zone.
5. Unplug the camera.
6. Press the shutter to wake the camera when the screen is off.
7. Press the shutter again to shoot.

The camera sleeps after 5 min idle. Hold the shutter for 5 s to put it to sleep sooner.

## In the box

- 1 × Quest Camera, assembled
- 1 × 32 GB microSD card, FAT32, installed
- 1 × Quick Start (this document)

## Inside the camera

- Seeed Studio XIAO ESP32-S3 Sense
- EEMB LP603449-PCM LiPo, 1100 mAh, 3.7 V
- PCF8523 real-time clock breakout, 0x68
- 0.96 in SSD1306 OLED, 128 × 64, I2C 0x3C
- microSD card, 32 GB, FAT32

**Enclosure:** printed PLA.

<!-- Layout notes: A6 portrait, 94 x 138 mm live area (5 mm safe margin, 6 mm right gutter). Lead with a prominent framed callout for "Before you start" (Bone #DCD3C2 fill, Ink #262C2B text, Copper #B87333 top rule) so the missing USB-C cable reads first. Pair the numbered steps with small line icons (cable, Wi-Fi, browser, clock, unplug, wake, shutter) or IBM Plex Mono step numerals in a single crisp column. Place "In the box" and "Not in the box" side by side as two equal-width, equal-height bordered blocks with identical heading weight, rule weight, and padding so both carry equal visual weight. Set "Inside the camera" as a compact stacked list below a thin Bone rule, followed by the "Enclosure" line, leaving optional room for a slim exploded-BOM strip underneath. -->
