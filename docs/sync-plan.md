# Network sync — optional vault plan

Status: **deferred**. The active Stage 3.5 design is
[onboard-plan.md](onboard-plan.md): the camera serves its own web UI and photos
stay on the card. This document is kept as the Stage 6 "vault" — a server that
pulls from the device's `/api/captures` when durability off the card matters.

## Decision

The camera syncs over a **known 2.4 GHz network** in station mode. Credentials
are provisioned once over USB-CDC and stored in NVS; the radio is only on while
a sync is in progress. USB stays as the provisioning and recovery path.

**No new hardware.** The ESP32-S3 already has 2.4 GHz Wi-Fi and BLE. The only
BOM item this stage adds is the U.FL antenna, which is already in the box and
must be fitted before the first scan (see [wiring.md](wiring.md)).

## Why station mode

| Option | Verdict |
|--------|---------|
| **STA to a known network** | Steady state. Zero user action once provisioned; server sees the photos; NTP fixes the clock for free. |
| SoftAP + browser | No good as primary: joining a device hotspot is clunky on phones, and it competes with the OLED/quest loop. Keep as a fallback for travel (M7). |
| USB-CDC + desktop agent | Keep, but demote to provisioning + repair. Requires a running app to sync — the opposite of what we want day to day. |
| USB mass storage | No. Needs `ARDUINO_USB_MODE=0`, exclusive SD access, and boot-button recovery. |
| BLE transfer | No. Too slow for JPEGs; BLE is only interesting for control later. |

The cost of this choice is honest: the camera is **2.4 GHz only**, so a
band-steering router, a captive portal, or a WPA2-Enterprise network will all
fail. That is acceptable for a personal device on a home network, but see
[Open questions](#open-questions).

## Constraints that shape the design

- **No RTC.** Until NTP succeeds, `captured_at` is a midnight-UTC guess
  ([app_state.cpp:53–56](../src/app_state.cpp#L53-L56)). Sync is the natural
  moment to fix the clock, and the catalog needs to know which timestamps are
  estimated.
- **No keyboard.** Credentials must arrive over a wire at least once. The
  serial console already exists, so provisioning rides on it.
- **Battery is coming.** One association + a few POSTs is cheap (~1–2 s of
  radio). Staying associated is not. Sync must be a short burst, never a
  background connection.
- **Camera + radio together.** Do not capture while the radio is transmitting;
  keep the camera idle during sync to avoid brownout and RAM pressure.
- **The sidecar is the source of truth.** The server is a copy, not the master.
  If they disagree, the card wins until an ACK is durable.

## Definition of done

With the device unplugged:

1. Shoot 2–3 quests across two days on a known network.
2. Power on at home. OLED shows `Sync 2/3`, then `Synced`.
3. Photos appear in the catalog with truthful `captured_at` and the right
   `quest_id`/`prompt` pair.
4. Sidecars on the card show `synced: true` (plus `synced_at`).
5. Kill the Wi-Fi mid-sync: captures stay `synced: false`, the OLED says
   `No WiFi`, and the next boot retries without duplicates.

## Architecture

One sync core, one transport. Wi-Fi is the first transport; USB-CDC later plugs
into the same interface for provisioning and repair.

```mermaid
flowchart LR
  subgraph fw [Firmware]
    App[AppState] --> Sync[SyncService]
    Sync --> Queue[Unsynced queue<br/>/captures/*.json]
    Sync --> Tx[SyncTransport]
    Tx --> Http[HttpSyncClient]
    Tx -.-> Usb[UsbSyncClient<br/>later]
    Http --> Link[WifiLink]
    Link --> Ntp[NTP / clock]
    Prov[NetProvisioning] --> Cfg[NetConfig NVS]
    Link --> Cfg
  end
  Http -->|"POST /captures<br/>GET /quests/today"| Api[FastAPI catalog]
```

| Module | Responsibility |
|--------|----------------|
| `src/net/net_config.*` | NVS `qc_net`: ssid, passphrase, token, device id. Compile-time `secrets.h` fallback for bench work. |
| `src/net/wifi_link.*` | `connect(timeout)`, RSSI/IP logging, `ensureTime()`, `disconnect()`. No HTTP knowledge. |
| `src/net/sync_client.h` | `SyncTransport` interface: `fetchTodayQuest`, `postCapture`. Mockable for native tests. |
| `src/net/http_sync_client.*` | `HTTPClient` implementation of that interface. |
| `src/sync_service.*` | Queue selection, batching, ACK rewrite, backoff. **No `WiFi.h` include** — host-testable. |
| `src/net/net_provisioning.*` | `NET …` serial commands → `NetConfig`. |
| `src/clock.*` (extend) | `setFromEpoch(time_t)` so NTP and the server can correct the date. |

Follow the existing pattern: thin interface, fake in `test/test_core`, logic
tested on the host exactly like `DisplayView` and `QuestStore`.

## Device page vs. catalog app

There are three tiers, and the rule is that **a browser may only talk to one
origin**. That single constraint decides the whole question.

| Tier | Lives on | Job |
|------|----------|-----|
| Device API | ESP32 | `GET /api/status`, `GET /api/captures`, `GET /captures/<stem>.jpg`, `POST /api/sync`. JSON + JPEG only, no build step. |
| Device page | ESP32, LittleFS | One self-contained HTML file served by the same origin as the API. Setup, status, "Sync now", travel-mode browsing. |
| Catalog app | Server (FastAPI) | History, search, durability, sharing. Never fetched from the camera's browser session. |

Why the device page and not "a local web app that pings the camera":

- **Mixed content.** If the app is served over HTTPS (or from `localhost` in a
  context browsers treat as secure), fetching `http://192.168.x.x` is blocked
  outright. No CORS header fixes this.
- **CORS and discovery.** Serving the app over plain HTTP from another host means
  adding CORS to the device *and* solving discovery: DHCP moves the IP, and
  mDNS (`questcam.local`) is reliable on macOS/iOS/Windows but flaky in mobile
  browsers, especially Android.
- **Same-origin is free.** When the device serves the page, `fetch('/api/...')`
  just works, in AP mode, on any phone, with no network of any kind.

Why the catalog still lives on the server:

- The SD card is the only copy of a capture until it is uploaded. A device-hosted
  gallery doesn't change that, and flash/SD failure loses the history.
- The device has 1.5 MB of LittleFS (the `spiffs` partition in the 8 MB table)
  and ~320 KB of internal RAM. That fits a 40–80 KB single-file page many times
  over, but it is not a place to keep years of photos or a rich client.

Budget check: the app partitions are 3.3 MB each and the FS partition is 1.5 MB,
so a single-file page plus a quest bank is a few percent of the filesystem. Serve
assets **pre-gzipped** with `Content-Encoding: gzip` — never compress on the fly
— and keep it to one HTML file with inline CSS/JS to minimize round trips.

Throughput reality: expect roughly 200–800 KB/s. A 50-shot gallery is ~3 MB of
JPEGs, so lazy-load images (`loading="lazy"`) and paginate; a capture-time
thumbnail is the lever if it still feels slow.

Power: serving keeps the radio associated, which is exactly what the burst-sync
design avoids. That is acceptable for a plugged-in camera or a deliberate
travel-mode session — put a ~2 minute idle timeout on the AP so it drops back to
sleep. When the device is in AP mode, also answer the OS captive-portal probes
(`/hotspot-detect.html`, `/generate_204`) so phones don't fight the connection.

This changes no hardware and adds no protocol: the device page is a second face
on the same `SyncService` and the same capture sidecars. It is worth building
after M4, not before.

## Contract v1

`POST /captures` takes the **JPEG as the raw body** with metadata in headers,
not multipart. Reason: `HTTPClient` has no clean streaming multipart writer, and
a known `Content-Length` from the SD file streams straight through. It also
makes idempotency trivial — the capture id travels in a header.

```http
POST /captures HTTP/1.1
Content-Type: image/jpeg
Content-Length: 48213
X-Device-Id: qc-3C8427
X-Capture-Id: capture_20261012_000042
X-Quest-Id: q01
X-Captured-At: 2026-10-12T18:24:05Z
X-Time-Source: ntp
Authorization: Bearer <device token>
```

| Response | Device action |
|----------|---------------|
| `201` / `200` | Rewrite sidecar `synced: true` + `synced_at`; continue batch. |
| `409` (already exists) | Treat as synced; do not duplicate. |
| `400` | Mark `sync_error`, skip this capture permanently, surface on OLED. |
| `401` / `403` | Stop batch, clear token, tell the user to re-provision. |
| `5xx`, timeout, DNS | Stop batch, keep `synced: false`, retry next cycle with backoff. |

`GET /quests/today` keeps the shape in [api-sketch.md](api-sketch.md); a `404`
falls back to the local day-of-year pick, which is already how the firmware
behaves. If NTP is blocked, parse the HTTP `Date` response header instead — that
covers the common "UDP 123 filtered" case for free.

## Data model deltas

Additive only; existing readers ignore unknown JSON keys.

| Sidecar field | Type | Notes |
|---|---|---|
| `capture_id` | string | Same as the filename stem; sent as `X-Capture-Id`. |
| `device_id` | string | Derived from the Wi-Fi MAC (`qc-3C8427`), stable without NVS. |
| `time_source` | string | `ntp` or `virtual`, so estimated timestamps are visible. |
| `synced_at` | string | ISO 8601, set when the ACK lands. |
| `sync_error` | string | Last permanent failure, for debugging. |

Server side, the minimum is three tables: `devices`, `quests`, `captures` with a
unique constraint on `(device_id, capture_id)` — that constraint is what makes
retries safe.

## Sync algorithm

```
if no credentials or no network       -> No WiFi, back off
link.connect(8s)                      -> fail: back off, keep captures
link.ensureTime()                     -> NTP, else HTTP Date header, else virtual
quest = transport.fetchTodayQuest()   -> 404: keep local quest
batch = oldest 8 sidecars where !synced && !sync_error
for each capture:
    r = transport.postCapture(meta, file stream)
    if r == 201/200/409: ack(rewrite sidecar atomically)
    elif r == 400:       write sync_error, continue
    elif r == 401:       stop, mark credentials invalid
    else:                stop, schedule backoff, break
link.disconnect()
```

Rules:

- **ACK after durability.** Write `*.json.tmp`, then rename. A power loss must
  never leave a sidecar that claims success.
- **Batch bound.** Eight captures keeps the radio burst under ~10 s at typical
  VGA sizes (~40–80 KB each).
- **Backoff in NVS.** `fail_count` drives 1 min → 5 min → 30 min → 6 h, reset on
  success. A camera carried into the field should not retry every boot.
- **Never delete from the card.** Photos are the product; the server is a copy.
- **One sync at a time.** A flag in `AppState` blocks a second trigger while a
  sync is running.

## Milestones

### M0 — Contract + fixture harness (no firmware)

- Write the FastAPI stub with the three endpoints, SQLite, and the unique
  constraint.
- Add a folder-ingest CLI that replays a copied `/captures` directory through
  the same API. This lets the contract, the idempotency behavior, and the
  gallery be tested today, before any radio code exists.
- Dump a real card from the current firmware and keep it as a fixture.

**Exit:** replaying the fixture twice produces no duplicates and a gallery page.

### M1 — Radio bring-up (isolated)

- `src/bringup/wifi/` + `[env:bringup_wifi]`, matching the existing bring-up
  pattern in [bringup.md](bringup.md).
- Scan, connect using `secrets.h`, print IP + RSSI, disconnect. Then NTP, print
  the resulting UTC time.
- No HTTP, no OLED, no capture logic.

**Exit:** `pio run -e bringup_wifi -t upload` joins the network and prints a
correct UTC time. Antenna fitted.

### M2 — Clock integration

- `QuestClock::setFromEpoch()`, called from the NTP result.
- `formatCapturedAt()` uses real time when known, and records `time_source`.
- `DATE`/`NEXT` remain for bench work but stop being the only source of truth.

**Exit:** native tests for epoch → Y/M/D conversion and leap years; a capture
taken after NTP carries a real timestamp.

### M3 — Contract hardening

- Sidecar fields from [Data model deltas](#data-model-deltas).
- `device_id` from MAC; `capture_id` in the sidecar.
- Decide and document the multipart → raw-body change in `api-sketch.md`.
- Auth: bearer token in NVS; `secrets.h` token for the bench.

**Exit:** device-independent captures; replaying an old capture returns `409`.

### M4 — SyncService + HTTP

- `SyncTransport` interface + `HttpSyncClient` (`HTTPClient`, optional
  `WiFiClientSecure`).
- SyncService queue, batch, ACK rewrite, backoff.
- Wire it into `AppState` (`AppPhase::Sync` already exists as a placeholder).

**Exit:** three captures upload end to end from the bench; kill the server
mid-batch and confirm no capture is marked synced.

### M5 — Provisioning over USB

- `NET SET <ssid> <pass>`, `NET TOKEN <token>`, `NET STATUS`, `NET CLEAR`,
  `NET SCAN` on the serial console; passphrase never echoed.
- Credentials in NVS `qc_net`; `secrets.h` only as a dev fallback.
- Update the desktop agent to offer "configure Wi-Fi" as a first-run step.

**Exit:** a factory-fresh device is provisioned from a terminal in under a
minute and syncs without a reflash.

### M6 — Triggers and feedback

- Triggers: attempt on boot (after 5 s), long-press shutter (≥1.5 s), and after
  a capture only if the last sync was recent and succeeded.
- OLED transient states: `Syncing…`, `Sync 2/3`, `Synced`, `No WiFi`,
  `Sync failed`, each returning to the quest view after ~2 s. Reuse the
  `Saved`-phase timeout pattern in [app_state.cpp:86–94](../src/app_state.cpp#L86-L94).
- Suppress sync while capturing; keep the camera idle during a sync.
- Optionally gate on battery level — **TBD**, see open questions.

**Exit:** the definition-of-done script passes on hardware.

### M7 — Hardening (optional, follow-on)

- mDNS discovery on the LAN (`questcam.local`).
- TLS with a pinned root CA for a non-LAN backend.
- Multi-network support (`NET ADD`) if the camera travels.

### M8 — Device page (independent, high value)

Can start as soon as the M3 contract is stable; does not block M4–M6.

- `DeviceApi` over `WebServer`: status, paginated capture index, JPEG streaming
  from SD, `POST /api/sync`.
- One pre-gzipped single-file page in LittleFS: setup, unsynced count, "Sync
  now", travel-mode gallery.
- AP mode with a per-device password (shown on the OLED), captive-portal probe
  responses, and an idle timeout that shuts the radio down.
- Serialize SD access: no capture while a file is being streamed, and vice versa.

**Exit:** from a phone with no app installed, join `QuestCam-XXXX`, open the page,
see today's quest and recent shots, and trigger a sync.

## Testing

| Layer | What |
|-------|------|
| Native (`pio test -e native`) | Unsynced queue selection, batch bounds, backoff schedule, ACK atomicity against a fake FS, epoch→date conversion, header formatting. |
| Stub server | Contract tests with `pytest` + `httpx`: 201, 409, 400, 401, 5xx, duplicate replay. |
| Fixture replay | M0 folder ingest, rerun on every CI build. |
| On-device | `bringup_wifi`, then the bench script: server up, three shots, sync, verify sidecars. |
| Wokwi (optional) | The diagram already uses `USB_SERIAL_JTAG`; Wokwi's virtual network can exercise the HTTP path without hardware. Nice-to-have, not a gate. |

CI gets the `native` tests plus `pytest` on the stub; the firmware build is
unchanged except for the new sources.

## Risks

| Risk | Mitigation |
|------|------------|
| Router is 5 GHz / band-steers | Explicit 2.4 GHz SSID for the camera; log the failure reason on the OLED and serial. |
| WPA3 or mixed-mode flakes | Prefer WPA2-PSK for v1; document the known-good config. |
| Captive portal / enterprise | Out of scope; provisioning says "home network". |
| NTP blocked | Fall back to the HTTP `Date` header, then to `virtual`. |
| Brownout on Wi-Fi TX | Camera idle during sync; batch bound; measure on battery in Stage 4. |
| RAM pressure | PSRAM is on; keep `fb_count = 1`; do not hold the frame buffer across a POST. |
| Duplicate uploads | `(device_id, capture_id)` unique constraint + `409` handling. |
| Credential leakage | Never echo the passphrase; `secrets.h` stays gitignored; token in NVS. |
| Card corruption on ACK | Temp file + rename; verify before flipping the flag. |
| Clock skew | NTP first, HTTP Date second, and label the source in every sidecar. |

## Open questions

1. **Backend host.** Laptop on the LAN (`http://192.168.x.x:8000`) for v1, or a
   public host with TLS from the start? TLS on the ESP32 costs ~30–40 KB during
   the handshake and a CA to maintain.
2. **Auth model.** One shared token for the prototype, or per-device tokens from
   day one? Per-device is barely more work and avoids a rewrite later.
3. **Quest rollover timezone. Resolved.** The camera now stores a POSIX time
   zone, rolls the quest over at local midnight, and records `captured_at` as
   local time with a UTC offset. A vault should treat `captured_at` as an
   offset-bearing timestamp, and old photos may still end in `Z`.
4. **Auto-sync vs. gesture. Resolved for v1.** No automatic uploads on battery
   boot; sync runs during a web session or while USB is present. Revisit when the
   optional vault lands.
5. **Battery sensing. Resolved.** The ESP32-S3 Sense has no battery ADC and no
   charge-status GPIO. Add a 100kΩ/100kΩ divider from `BAT+` to `D1` and a
   USB-present divider on `D2`; the RTC shares `D4`/`D5`. See
   [power.md](power.md). For v1, gate auto-sync on `usbPresent()` rather than on
   battery percentage; percentage gating can follow once the divider is
   calibrated.

## Out of scope

- BLE photo transfer.
- USB mass storage mode.
- A mobile app (the catalog web gallery is the v1 viewer).
- Multi-device account management.
- Background/continuous Wi-Fi.
