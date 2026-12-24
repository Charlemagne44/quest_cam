# microSD / LittleFS layout

The camera uses two filesystems:

- **microSD (FAT32)** — photos, the capture index, and optional UI overrides.
  Removable, so every file here stays useful without the device.
- **LittleFS (1.5 MB flash partition)** — the quest bank and the web UI that
  ships with the firmware. Always present, even with no card.

```
/                              # microSD root (FAT32)
  captures/
    index.jsonl                # one JSON object per capture, oldest first
    capture_20261012_000042.jpg
    capture_20261012_000042.json
    capture_20261012_000043.jpg
    capture_20261012_000043.json
  quests/
    quests.json                # optional override; same schema as LittleFS
  www/                         # optional UI override, served before LittleFS
    index.html
    index.html.gz
```

```
/                              # LittleFS root
  quests/
    quests.json                # seed bank from data/quests
  www/
    index.html                 # built from web/index.html
    index.html.gz              # built by tools/build_web.py
```

## Serving order

1. `www/` on the SD card (drop files on the card to update the UI without a
   reflash).
2. `www/` in LittleFS (the copy installed by `pio run -t uploadfs`).
3. A recovery page compiled into the firmware.

Gzipped assets are preferred when the browser sends `Accept-Encoding: gzip`.

## `captures/index.jsonl`

Appended after each successful capture; rebuilt from sidecars when missing or
via `INDEX REBUILD` / `POST /api/index/rebuild`.

```json
{"id":"capture_20261012_000042","quest_id":"q01","prompt":"Find a strong shadow","captured_at":"2026-10-12T14:24:05-04:00","time_source":"ntp","bytes":48213}
```

One object per line, oldest first. The gallery pages backwards through it. A
deleted capture is removed from the index by rewriting the file.

`quest_id` and `prompt` are copied from the active quest at shutter time, so a
photo keeps its original quest after the daily prompt changes. The gallery uses
those fields for the caption on each thumbnail and in the lightbox.

**Free shots** (taken in free-shoot mode) have an empty `quest_id` and an empty
`prompt`. There is no separate flag: no quest means free. The gallery captions
them "Free shot".

`captured_at` is local time with a numeric UTC offset. See
[Timestamps](#timestamps).

## Capture sidecar schema

Each `capture_YYYYMMDD_NNNNNN.json`:

| Field | Type | Example |
|-------|------|---------|
| `quest_id` | string | `"q01"`, or `""` for a free shot |
| `prompt` | string | `"Find a strong shadow"`, or `""` for a free shot |
| `captured_at` | string | `"2026-10-12T14:24:05-04:00"` |
| `image` | string | `"/captures/capture_20261012_000042.jpg"` |
| `time_source` | string | `"ntp"`, `"browser"`, or `"virtual"` |
| `bytes` | number | `48213` |
| `synced` | bool | deprecated, always `false`; the card is the only copy |

## Timestamps

`captured_at` is the camera's **local** time followed by the UTC offset in effect
at that moment: `2026-11-20T10:30:05-05:00`. The offset follows daylight saving,
so a photo from July and one from November in the same zone carry different
offsets. The filename date (`capture_20261120_…`) is the local date too.

The zone is a POSIX TZ rule stored in NVS (`qc_cal` / `tz`, default `UTC0`) and
set from the web page or the serial `TZ` command. The clock itself stays UTC;
only the displayed and recorded form is local.

Photos taken before the camera had a zone end in `Z` (UTC), for example
`2026-10-12T18:24:05Z`. They are not rewritten. Readers should accept both, and
the web page converts the old ones to the viewing browser's local time.

`time_source` makes estimated timestamps visible: `virtual` means no NTP or
browser had set the clock when the photo was taken.

Filenames combine the capture date with a persistent sequence (`/captures/…`).
The sequence lives in NVS (`qc_cap` namespace), so a reboot resumes at the next
number. `CaptureService` also skips stems already on the card (for example after
an NVS erase).

## `quests/quests.json`

JSON array matching the embedded bank. `bias` is optional; absent means the
prompt works any time of year:

```json
[
  {"id": "q001", "prompt": "Find a strong shadow"},
  {"id": "q307", "prompt": "Something spooky!", "bias": "autumn"}
]
```

Loaded from SD first, then LittleFS, then the embedded 12 prompts. The web UI
can replace it (`POST /api/quests`); edits are validated and written atomically.

The curated bank is 366 prompts (365 plus one leap-day spare), about 22 KB. It
requires the 64 KB loader cap and the season-aware scheduler described in
[quest-scheduling.md](quest-scheduling.md); older firmware with the 16 KB cap
will reject it and fall back to the embedded 12. Do not upload the new
filesystem to older firmware unless that fallback is acceptable.

## Card notes

- Format **FAT32**; cards above 32 GB often arrive exFAT and may not mount.
- The SD bus is tried at 40, 20, 10, then 4 MHz. Breadboard jumpers usually
  settle at 10–20 MHz; the soldered harness should hold 40.
- Never remove the card while the camera is writing. Long downloads may delay a
  shutter press because the HTTP server and capture share the loop.
