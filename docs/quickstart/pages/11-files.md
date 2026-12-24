---
page: 11
title: "Files"
spread: "5 (right)"
doc: QC-QS-001
rev: A
model: QC-01
trim: "105 x 148 mm (A6 portrait)"
status: "ready"
assets: ["../assets/figures/file-tree.png"]
---

# Files

Photos are plain files on a 32 GB FAT32 microSD card. The card is readable on any computer, and no proprietary catalog is required.

![File tree showing the microSD card and /captures/ directory](../assets/figures/file-tree.png)

*Fig. 12 — File tree. Each capture writes a JPEG and a JSON sidecar alongside the index.*

All files sit inside `/captures/`:

- `/captures/capture_YYYYMMDD_NNNNNN.jpg` — 640 × 480 JPEG with EXIF orientation written.
- `/captures/capture_YYYYMMDD_NNNNNN.json` — plain JSON sidecar (`quest_id`, `prompt`, `captured_at`, `image`, `time_source`, `bytes`).
- `/captures/index.jsonl` — one JSON object per line, oldest first.

The sidecar records the prompt and the time. A year of daily shooting uses a small fraction of the card.

Pull the card while the camera is asleep. The camera mounts the card when it wakes, and retries on capture if inserted while awake.

The card is removable. The battery is not.

<!-- Layout notes: A6 portrait (105 × 148 mm), 3 mm bleed, 5 mm safe area, 6 mm gutter, 120 gsm uncoated on paper (#F4EFE4), ink (#262C2B; 100K for small text). Set heading, body, and caption in IBM Plex Sans; paths and JSON field names in IBM Plex Mono. Keep Fig. 12 full-width across the live area (94 mm wide). -->
