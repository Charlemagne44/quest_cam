---
page: 4
title: "Power and sleep"
spread: "2 (left)"
doc: QC-QS-001
rev: A
model: QC-01
trim: "105 x 148 mm (A6 portrait)"
status: "ready"
assets: ["../assets/figures/state-diagram.png", "../assets/figures/power-chart.png"]
---

# Power and sleep

**There is no power switch.**

The camera sleeps when idle, with the display and Wi-Fi off. Press the shutter to wake it. A press from sleep only wakes; it does not capture. After 5 minutes without input or a page request, it sleeps again. Hold the shutter for 5 seconds to sleep sooner without keeping free shoot toggled.

![State diagram showing Sleep, Quest, Capture, Saved, Free shoot, and USB charging transitions](../assets/figures/state-diagram.png)

*Fig. 04 — Sleep, wake, and capture states. Every shutter press or page request resets the 5-minute idle timer.*

**Charging.** Connect USB-C to charge the 1100 mAh LiPo battery. Charging takes 10–12 hours, about 12 hours for a full charge. The camera can run while connected and still follows the 5-minute idle timeout. There is no external charge indicator.

**Clock.** The PCF8523 RTC keeps the date and the day’s quest using the main battery. There is no coin cell. If the battery is disconnected or fully drained, the clock stops. The next Wi-Fi connection or web page sets it.

![Log-scale bar chart of current draw across sleep, awake without Wi-Fi, awake with Wi-Fi, and capture peak](../assets/figures/power-chart.png)

*Fig. 05 — Typical current draw, log scale. Nominal battery life: up to 10 days daily use; up to 14 days standby.*

<!-- Layout notes: A6 portrait (105 × 148 mm), verso (left-hand page of spread 2), 3 mm bleed, 5 mm safe area, 6 mm gutter, 120 gsm uncoated on paper (#F4EFE4). Place Fig. 04 (`state-diagram.png`) in the upper two-thirds and Fig. 05 (`power-chart.png`) in the lower third; keep both flat and crisp at A6 with no 3D elements. Set headings, body, and captions in IBM Plex Sans (ink #262C2B; 100K for small text). -->
