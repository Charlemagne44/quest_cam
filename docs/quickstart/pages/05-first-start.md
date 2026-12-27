---
page: 5
title: "First start"
spread: "2 (right)"
doc: QC-QS-001
rev: A
model: QC-01
trim: "105 x 148 mm (A6 portrait)"
status: "ready"
assets: ["../assets/figures/first-connection.png", "../assets/screens/access-point.png"]
---

# First start

The camera opens its own Wi-Fi network until you save one.

![First connection diagram: camera Wi-Fi network to phone to browser at 192.168.4.1](../assets/figures/first-connection.png)

*Fig. 06 — First connection. Join the camera directly, then open its local web page.*

1. Connect USB-C to power the camera.
2. Join `QuestCam-XXXX` on your phone or computer. The network name and password appear beside a QR code on the screen for 15 seconds (`questcam` followed by the same four characters as the network name).
3. Scan the QR code, or open `http://192.168.4.1/` in a browser.
4. Set the time zone.
5. Add your home Wi-Fi.
6. Unplug the camera. It sleeps after 5 minutes idle, or hold the shutter for 5 seconds to sleep sooner. Press the shutter to wake it.

![Access point screen showing a QR code for http://192.168.4.1/ with SSID QuestCam-3C84 and password questcam3C84](../assets/screens/access-point.png)

*Access-point screen. Shown for 15 seconds with your camera’s four-character code; scan the code or open the URL.*

**No internet.** If your phone says the network has no internet, stay connected. It is the camera.

<!-- Layout notes: A6 portrait (105 × 148 mm), 3 mm bleed, 5 mm safe area, 6 mm gutter, 120 gsm uncoated on paper (#F4EFE4), right-hand page. Place Fig. 06 near the top on the paper ground (no gradient). Keep the 128 × 64 access-point screen art (`access-point.png`, 8× nearest-neighbor, 1-bit) framed in the active window area, compact below or beside the steps. Set headings and body in IBM Plex Sans (ink #262C2B; 100K for small text) and SSID, password, and URL in IBM Plex Mono. Set the no-internet note at the foot of the page with a subtle 0.5 pt copper (#B87333) rule. -->
