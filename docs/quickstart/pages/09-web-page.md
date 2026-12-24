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

![OLED status screen showing Wi-Fi connected and example IP address 192.168.1.42](../assets/screens/wifi-connected.png)

*Fig. 10 — Shutter gesture timeline (reused from page 8) and OLED notice showing `Wi-Fi connected` with an example IP address.*

The web page is available whenever the camera is awake. It uses HTTP only.

1. Press the shutter to wake the camera.
2. Wait for the screen notice. With saved networks, the camera joins the strongest matching 2.4 GHz Wi-Fi network automatically and shows `Wi-Fi connected` and its IP address for 2.5 seconds. Otherwise it opens `QuestCam-XXXX` and shows `questcamXXXX` for 6 seconds.
3. Join the same network on your phone or computer.
4. Open `http://questcam.local/` on Apple platforms or Windows, or enter the IP address shown on the screen. On Android, use the IP address. For `QuestCam-XXXX`, open `http://192.168.4.1/`.

The page has four tabs: Quest, Gallery, Wi-Fi, and Settings.

Every page request resets the five-minute sleep timer. When the camera sleeps, Wi-Fi turns off. Press the shutter to wake it again, or hold the shutter for 5 seconds to sleep sooner.

<!-- Layout notes: A6 portrait (105 × 148 mm), 3 mm bleed, 5 mm safe area, 6 mm gutter, 120 gsm uncoated on paper (#F4EFE4). Place `gesture-timeline.png` (reused from page 8) across the top at full text width, with `wifi-connected.png` (8× print master, nearest-neighbor; place within an OLED active-area frame, not stretched edge-to-edge) below it and an optional simple phone/browser address-bar frame. Set headings, body, and caption in IBM Plex Sans and screen strings/URLs in IBM Plex Mono (ink #262C2B; 100K for small text). Keep the IP address prominent; `questcam.local` is for Apple platforms and Windows only. -->
