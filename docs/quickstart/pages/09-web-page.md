---
page: 9
title: "Web page"
spread: "4 (right)"
doc: QC-QS-001
rev: A
model: QC-01
trim: "105 x 148 mm (A6 portrait)"
status: "ready"
assets: ["../assets/screens/wifi-connected.png", "../assets/figures/gesture-timeline.png"]
---

# Web page

![Shutter hold gesture timeline: press to wake or capture, hold 2 s for free shoot, hold 5 s for deep sleep](../assets/figures/gesture-timeline.png)

![OLED QR screen encoding http://192.168.1.42/ on a white background](../assets/screens/wifi-connected.png)

*Fig. 10 — Shutter gesture timeline (reused from page 8) and the connection QR for `http://192.168.1.42/`.*

The web page is available whenever the camera is awake. It uses HTTP only.

1. Press the shutter to wake the camera.
2. Wait for the connection. With saved networks, the camera joins the strongest matching 2.4 GHz Wi-Fi network automatically and leaves the quest on screen; type `QR` on serial to show a QR code for `http://<ip>/` for 10 seconds. Otherwise it opens `QuestCam-XXXX` and shows a QR code for `http://192.168.4.1/` with the network name and password beside it for 15 seconds.
3. Join the same network on your phone or computer.
4. Scan the QR code, or open `http://questcam.local/` on Apple platforms or Windows. On Android, type `QR` on serial and scan the code, or use the IP address from serial `STATUS`.

The page has four tabs: Quest, Gallery, Wi-Fi, and Settings.

Every page request resets the five-minute sleep timer. When the camera sleeps, Wi-Fi turns off. Press the shutter to wake it again, or hold the shutter for 5 seconds to sleep sooner.

<!-- Layout notes: A6 portrait (105 × 148 mm), 3 mm bleed, 5 mm safe area, 6 mm gutter, 120 gsm uncoated on paper (#F4EFE4). Place `gesture-timeline.png` (reused from page 8) across the top at full text width, with `wifi-connected.png` (8× print master, nearest-neighbor; place within an OLED active-area frame, not stretched edge-to-edge) below it and an optional simple phone/browser address-bar frame. Set headings, body, and caption in IBM Plex Sans and screen strings/URLs in IBM Plex Mono (ink #262C2B; 100K for small text). `wifi-connected.png` now shows the connection QR on a white background; keep its light field clean against the paper. `questcam.local` is for Apple platforms and Windows only. -->
