# Device HTTP API

Implemented by `src/device_api.cpp` and used by the onboard page in
`web/index.html`. Same origin as the UI, so there is no CORS layer. This
replaces the old "future Wi-Fi sync" sketch: the device is the source of truth
and photos stay on the card.

Base URL: `http://questcam.local/`, the DHCP address encoded in the OLED QR
(also printed by serial `STATUS`), or `http://192.168.4.1/` in access-point
mode.

## `GET /api/status`

```json
{
  "device_id": "qc-3C8427",
  "fw": "1.5",
  "fw_build": 10500,
  "hostname": "questcam",
  "mode": "online",
  "ssid": "HomeBase",
  "ip": "192.168.1.42",
  "rssi": -51,
  "ap_active": false,
  "failure": "none",
  "failure_ssid": "",
  "date": "2026-10-12",
  "time": "2026-10-12T14:24:05-04:00",
  "time_source": "ntp",
  "tz": "EST5EDT,M3.2.0,M11.1.0",
  "utc_offset": -14400,
  "capture_mode": "quest",
  "quest": {"id": "q01", "prompt": "Find a strong shadow"},
  "captures": 12,
  "index_ready": true,
  "index_error": "",
  "card": {"mounted": true, "total": 31914983424, "used": 1835008},
  "camera": true,
  "uptime": 412
}
```

`mode` is the network mode: `boot`, `scanning`, `connecting`, `online`, or `ap`.
`time_source` is `ntp`, `browser`, or `virtual`.

`date` and `time` are the camera's **local** date and time. `time` carries the
UTC offset (`-04:00`), and `date` is the quest day, which rolls over at local
midnight. `tz` is the POSIX TZ rule in effect (default `UTC0`) and `utc_offset`
is the current offset in seconds east of UTC, daylight saving included.

`capture_mode` is `quest` or `free`. In `free` mode shutter presses save photos
with no quest tag; `quest` is still today's prompt, so a client can offer the
way back.

## `GET /api/captures?limit=24&before=<id>`

Newest first. `limit` is clamped to 1–24 (one `CapturePage`). `before` is the
`next` cursor from the previous page.

```json
{
  "items": [
    {
      "id": "capture_20261012_000042",
      "quest_id": "q01",
      "prompt": "Find a strong shadow",
      "captured_at": "2026-10-12T14:24:05-04:00",
      "time_source": "ntp",
      "bytes": 48213,
      "url": "/captures/capture_20261012_000042.jpg"
    }
  ],
  "next": "capture_20261012_000041",
  "total": 42
}
```

`next` is empty on the last page.

`captured_at` is local time with the offset in effect when the photo was taken.
Photos taken before the camera had a time zone end in `Z` (UTC) instead; clients
should accept both. A **free shot** has an empty `quest_id` and an empty
`prompt`.

## `GET /captures/<id>.jpg`

Streams the JPEG from the card with
`Cache-Control: public, max-age=31536000, immutable` (filenames are unique).
`404` when missing, `400` for an invalid id.

## `DELETE /api/captures/<id>`

Removes the JPEG, the sidecar, and the index row.

```json
{"ok": true, "removed_files": true, "removed_index": true}
```

## `POST /api/time`

```json
{"epoch": 1791829445, "tz": "EST5EDT,M3.2.0,M11.1.0"}
```

Both fields are optional, but at least one is required.

- `epoch` sets the clock and marks `time_source: "browser"`. Rejects epochs
  outside 2020–2100 and large backwards jumps (`400 implausible epoch`).
- `tz` is a POSIX TZ rule: a standard name and offset, and when there is
  daylight saving, a DST name and both transition rules
  (`EST5EDT,M3.2.0,M11.1.0`, `IST-5:30`, `<-03>3`). It is validated, persisted,
  and applied before `epoch`. A bad rule returns `400 invalid time zone` and
  changes nothing. A request with only `tz` leaves the clock alone.

Response: `{"ok":true,"time":"…","epoch":…,"source":"browser","tz":"…"}`. The
quest is refreshed afterwards, because changing the zone can change the local
date.

## `POST /api/mode`

```json
{"mode": "free"}
```

`mode` is `quest` or `free`. Free shoot is scoped to the current **local day**:
it lapses at local midnight, and a reboot or deep sleep during that day keeps
it. Anything else returns `400`. Response: `{"ok":true,"mode":"free"}`.
This is the same switch as holding the shutter button for about two seconds.

## `GET /api/quests` · `POST /api/quests`

`GET` returns `{"items":[{"id","prompt"}],"count":N}`.

`POST` takes a raw JSON array (≤ 16 KB), validates it in a scratch store, writes
`/quests/quests.json` to SD (or LittleFS), then applies it. Invalid input returns
`400` and leaves the active bank untouched.

## Wi-Fi

| Method | Path | Body / query |
|---|---|---|
| `GET` | `/api/networks` | stored SSIDs, priority, hidden, connected — never passwords |
| `POST` | `/api/networks` | `{"ssid","pass","hidden"}`; duplicate SSID replaces |
| `DELETE` | `/api/networks?ssid=…` | forget one network |
| `POST` | `/api/networks/reorder` | `{"order":["A","B"]}` — must list every saved network once |
| `POST` | `/api/networks/connect` | `{"ssid":"…"}` — switch immediately |
| `GET` | `/api/networks/scan` | `{"nets":[{"ssid","rssi","auth","known"}]}` (2–3 s) |

`GET /api/networks` also returns `mode`, `ssid`, `ip`, `failure`,
`failure_ssid`, and `ap_ssid`.

## Maintenance

| Method | Path | Purpose |
|---|---|---|
| `GET` | `/api/config` | device id, hostname, firmware, AP SSID, profile count |
| `POST` | `/api/index/rebuild` | rebuild `index.jsonl` from sidecars; returns `{"count":N}` |

## Firmware update

Optional self-hosted OTA. Empty `url` disables checks. See [ota.md](ota.md).

### `GET /api/update`

```json
{
  "url": "https://updates.example.com/questcam",
  "state": "available",
  "current_version": "1.5",
  "current_build": 10500,
  "last_error": "",
  "pending": {"version": "1.6", "build": 10600, "size": 1234567}
}
```

`state` is `idle`, `checking`, `available`, `applying`, or `error`. `pending` is
present only when `state` is `available`.

| Method | Path | Purpose |
|---|---|---|
| `GET` | `/api/update` | configured base URL, state, current/pending build |
| `POST` | `/api/update` | `{"url":"https://…"}` save or `{"url":""}` clear |
| `POST` | `/api/update/check` | fetch manifest now (requires STA online). Empty body uses the saved URL; `{"url":"https://…"}` checks that host without saving |
| `POST` | `/api/update/apply` | flash pending image; `202` then reboot |

## Captive portal

In access-point mode these return a `302` to `http://192.168.4.1/`:
`/generate_204`, `/hotspot-detect.html`, `/connecttest.txt`, `/ncsi.txt`.

## Errors

JSON bodies: `{"error":"message"}` with `400`, `404`, or `413`. The static file
handler returns plain text for unknown paths.

## Auth

None. Read routes are open on the LAN, mutating routes assume a trusted network
or the WPA2-protected access point. Add a per-device token if the camera ever
leaves the house. The deferred vault ([sync-plan.md](sync-plan.md)) would use a
bearer token over TLS.
