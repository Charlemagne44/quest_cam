---
page: 13
title: "Troubleshooting"
spread: "6 (right)"
doc: QC-QS-001
rev: A
model: QC-01
trim: "105 x 148 mm (A6 portrait)"
status: "ready"
assets: []
---

# Troubleshooting

| Symptom | Try |
|---|---|
| The screen is blank. | Press the shutter to wake the camera. If it stays blank, connect USB-C to charge. |
| Your phone says the network has no internet. | Stay connected. It is the camera. |
| The `QuestCam-XXXX` password disappeared. | Enter `questcam` followed by the four characters after `QuestCam-`, or type `QR` on serial to show the connection screen again. |
| `questcam.local` does not open. | Type `QR` on serial and scan the connection QR code, use the IP from serial `STATUS`, or `http://192.168.4.1/` when joined to `QuestCam-XXXX`. On Android, scan the QR code. |
| The web page stopped loading. | The camera went to sleep after five minutes idle. Press the shutter to wake it. |
| The date or quest is wrong. | Wake the camera on Wi-Fi, or open the web page and set the time zone. |
| Photos are dark. | There is no flash. Use daylight. |
| The screen says `No SD card`. | Insert or reseat the card, then press the shutter again. |
| Photos are missing from the gallery. | Reseat the card while the camera is asleep, then wake it. Open Settings → rebuild index. |
| The camera will not wake. | Charge it over USB-C, or try USB power. There is no external charge indicator. |

<!-- Layout notes: A6 portrait (105 × 148 mm), 3 mm bleed, 5 mm safe area, 6 mm gutter, 120 gsm uncoated on paper (#F4EFE4), right-hand page. Clean two-column table sized to fit one page comfortably (roughly 38% Symptom / 62% Try, 94 mm live width), separated by thin bone (#DCD3C2) horizontal rules and a 0.5 pt copper (#B87333) header rule. No screenshots or illustrations; one small icon per row at most if needed during final layout. Set heading and body in IBM Plex Sans (ink #262C2B; 100K for small text) and screen strings, hostnames, passwords, and URLs in IBM Plex Mono. -->
