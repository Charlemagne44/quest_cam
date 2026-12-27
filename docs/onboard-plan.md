# Onboard web app — Stage 3.5 (revised)

Status: **implemented** (Stage 3.5). This replaced the server-push design in
[sync-plan.md](sync-plan.md); that document stays as the optional "vault" for
Stage 6. Hardware verification of the access point, gallery, and download-all is
the remaining step.

## Decision

The camera is the catalog. Photos live **only** on the microSD card, and the
ESP32 serves the entire web UI itself, over either a known network (STA) or its
own access point (AP). No server, no desktop agent, no account.

Consequences, accepted deliberately:

- The card is the single copy. Durability is a UI feature ("Download all"),
  not a guarantee.
- Two ways to get photos off: the browser, or pull the FAT32 card and read it
  on any computer. The card stays **FAT32, JPEG + sidecar JSON**, so it is
  self-describing even without the device.
- No remote quest authoring except through the device page.

## Capacity sanity check

| Item | Size | On 32 GB |
|---|---|---|
| VGA JPEG (current, q12) | 40–80 KB | ~400k–800k photos |
| 1600×1200 JPEG (later) | 150–300 KB | ~100k–200k photos |
| Sidecar JSON | ~250 B | negligible |
| Index line | ~120 B | ~12 MB for 100k captures |
| Web UI | 30 KB raw / 12 KB gzip | rounding error |

Storage is not the constraint. Radio time, SD bus speed, and directory scanning
are.

## Where the UI lives

Three locations, in priority order:

1. **`/www` on the SD card** — normal case. UI updates are "copy a file onto the
   card," no reflash. The user can break it, which is acceptable for a personal
   device.
2. **LittleFS (1.5 MB partition)** — fallback copy shipped with the firmware, so
   the page works before the card is ever inserted, and after a card swap.
3. **A recovery page compiled into the firmware** (~4 KB in `PROGMEM`) — the
   last resort. If neither SD nor LittleFS has a usable page, the device still
   serves something that says "insert a card" and offers a status readout.

That layering matters: a device-hosted UI that can 404 itself into a brick is a
bad trade.

### Asset budget

| Asset | Target |
|---|---|
| `index.html` — markup, CSS, JS inline | 30 KB raw, ~10 KB gzip |
| `app.js` — only if the page outgrows one file | 20 KB raw, ~8 KB gzip |
| Icons | inline SVG, zero requests |
| Fonts | system stack (`system-ui`, `-apple-system`). **No web fonts** — a single WOFF2 is bigger than the whole app. |

Keep it to one file for as long as possible. Every extra request costs a
round trip on a single-threaded server.

## Serving rules

- **Pre-gzip, never at runtime.** Ship `index.html.gz`, set
  `Content-Encoding: gzip`, and `streamFile()` it. Runtime compression burns CPU
  and RAM for nothing.
- **`Content-Length` is always known** (it is a file), so no chunked encoding.
  `WebServer::streamFile` handles this.
- **Cache hard on photos, never on HTML.**
  `Cache-Control: public, max-age=31536000, immutable` for `/captures/*.jpg`
  (filenames are unique), `no-cache` for the page itself.
- **Sanitize paths.** Decode, reject `..`, reject anything outside `/www`.
  `WebServer` hands you a decoded URI; do not concatenate it blindly.
- **One client at a time.** `WebServer` is single-threaded. The browser opens
  ~6 sockets; requests queue. Lazy-load images and paginate; don't try to serve
  a 200-item grid.
- **Stream, don't buffer.** A JPEG never enters RAM whole.
- **No HTTPS.** A self-signed cert is a browser warning and a support burden, so
  the page is plain HTTP and LAN/AP only. This rules out service workers, PWA
  install, and the camera/Bluetooth device APIs — none of which this UI needs.
- **Poll, don't push.** Core `WebServer` has no WebSocket. The page polls
  `/api/status` every 1–2 s only while a job is running, plus a 60 s heartbeat
  while a web session is open so the power manager does not sleep the device
  mid-read.

## Power and sleep (Stage 4)

The camera is not always on. WiFi and the web server run only during a web
session: long-press the shutter (or connect USB) to start one, and the session
ends after 10 minutes with no HTTP request. The device then shows the quest and
deep-sleeps. The UI must tolerate a cold start and a short connection window;
do not assume a persistent socket. Battery, RTC, and sleep details:
[power.md](power.md).

## Throughput

The real bottleneck is `SD.begin(21, SPI, 4000000)` in
[capture_service.cpp:41](../src/capture_service.cpp#L41). At 4 MHz expect
~200–400 KB/s, so a 60 KB photo takes ~0.2 s and a 50-shot gallery ~10 s.

Raising to 20–40 MHz moves that into the 1–4 MB/s range. The breadboard jumpers
may not hold 40 MHz; the soldered harness will. Treat the clock bump as a
milestone with a retry ladder (40 → 20 → 10 MHz) rather than a constant change.

## Reachability — how the phone finds the camera

Principle: **the camera is a client on the network, not an access point.** AP
mode is the emergency fallback, never the default. That is what removes the
"switch Wi-Fi networks" step from normal use.

| Where you are | Camera's role | Phone's action | Switch networks? |
|---|---|---|---|
| Home | STA on the house network | Scan the OLED QR or open `http://questcam.local` | **No** |
| Away, phone in pocket | STA on the phone's hotspot | Enable hotspot, open the camera URL | **No** |
| No network at all | SoftAP | Join `QuestCam-XXXX` | Yes — last resort |
| Another city | STA at home + VPN, or a relay | VPN in, or open the hosted page | No — needs infrastructure |

Details that decide whether this actually works:

- **Provisioning is the only moment a switch might be needed**, and it happens
  once. Three ways in, best first: BLE via `WiFiProv` (no switch, needs an app),
  USB serial from a laptop (no switch, needs a cable), AP setup page (one
  switch, no extra software). After that the camera remembers the network in NVS.
- **QR code on the OLED (implemented).** A version 2 (25×25) QR at 2 px/module
  (50×50 px) fits on the 128×64 panel. A normal startup connection to a saved
  network leaves the quest on screen; later online transitions show a QR for
  `http://<ip>/` for 10 seconds. In AP fallback it shows a QR for
  `http://192.168.4.1/` for 15 seconds beside the network name and password;
  the full `WIFI:T:WPA;S:<ssid>;P:<pass>;;` payload needs a larger version, so
  the URL QR plus credentials is the reliable path on this display. Serial `QR`
  re-shows the current connection QR.
- **mDNS is not universal.** `questcam.local` resolves on Apple platforms and
  Windows; many Android browsers do not resolve `.local` at all. Print the IP on
  the OLED, and use a DHCP reservation (or a static IP) so it stops moving.
- **Client isolation is the silent killer.** Guest and IoT SSIDs often block
  device-to-device traffic, so the phone and camera are "on the same network"
  but cannot see each other. If it appears unreachable at home, check this
  before suspecting the firmware. A normal SSID with isolation off is the fix.
- **Phone hotspot caveat:** on iOS, enable "Maximize Compatibility" so the
  hotspot offers 2.4 GHz — the S3 has no 5 GHz radio and will not see it
  otherwise.
- **AP + STA concurrently is possible** (`WIFI_AP_STA`), but it does not solve
  the switching problem — the phone still has to join the AP — and it keeps the
  radio awake. Not worth it for v1.
- **"Anywhere" in the literal sense needs infrastructure.** There is no
  local-only design that reaches the camera from another city; it is either a
  home VPN (no new hardware, technical) or the deferred vault/relay. Decide
  later whether that matters.

## Known networks

The camera keeps an ordered list of networks and joins the best one it can
currently see. Home and phone hotspot are just two entries; nothing else in the
firmware cares which is which.

### Profile store

One versioned JSON blob in NVS, namespace `qc_net`, key `nets` — not one NVS key
per network, so adding, reordering, and deleting stay atomic:

```json
{
  "v": 1,
  "last_good": "HomeBase",
  "nets": [
    {"ssid": "HomeBase",      "pass": "…", "prio": 0, "hidden": false},
    {"ssid": "Phone Hotspot", "pass": "…", "prio": 1, "hidden": false}
  ]
}
```

The NVS partition is 20 KB; ten profiles are roughly 1.2 KB, so capacity is a
non-issue. Cap the list at ten anyway — an unbounded list turns the boot scan
into a lottery.

Two rules that protect the flash:

- **Never write on boot.** Persist only when the user adds, removes, or reorders
  a profile, or when `last_good` actually changes.
- **Passwords are plaintext in NVS.** Acceptable for a personal device; NVS
  encryption needs an eFuse key and is out of scope. Do not print them in logs.

### Selection algorithm

Scan once, then intersect — do not blindly try profiles in order. Blind attempts
cost 8 s each and make the camera feel broken when home is out of range.

```
profiles = load()
if none                      -> start AP fallback
scan once (~2-3 s)           -> visible = {ssid -> rssi, auth}
candidates = visible ∩ profiles, sorted by prio (last_good wins ties)
for up to 3 candidates:      -> 8 s timeout each, 25 s total budget
    connect(); break on success
if nothing worked:
    try hidden profiles once (they never appear in a scan)
    else start AP fallback
```

- **Distinguish the failure modes.** `WL_NO_SSID_AVAIL` means out of range —
  skip instantly. `WL_CONNECT_FAILED` means a wrong password — stop retrying
  that profile this boot and say so on the page. Conflating them turns a typo
  into a 25-second hang.
- **Call `WiFi.scanDelete()`** after reading results; scan results allocate heap.
- **Set the country code** (`WiFi.setCountry`) so channels 12–13 behave and the
  radio is compliant for where the camera actually is.
- **Do not target captive-portal networks.** A hotel Wi-Fi may associate but
  block phone-to-camera traffic; the hotspot is the right answer there.

### Managing the list

Three doors, in priority order:

1. **The web page, while connected** — list, add, reorder, delete. This is the
   normal path: add your phone's hotspot once at home, before you travel.
2. **The AP fallback page, when nothing connects** — the page runs a scan and
   offers nearby SSIDs by name, so you pick one and type the password. This is
   both the first-run bootstrap and the recovery path when every stored network
   is gone.
3. **USB serial** (`NET LIST` / `NET ADD` / `NET DEL`) for the bench.

Never return stored passwords to the browser. `GET /api/networks` returns SSIDs,
priorities, and the last error only.

## API surface

All JSON, all same-origin, all served by the device.

| Method | Path | Purpose |
|---|---|---|
| `GET` | `/api/status` | device id, fw, local date + `time_source`, time zone, `capture_mode`, today's quest, unsynced/counts, SD + RSSI, uptime |
| `GET` | `/api/captures?limit&before` | paginated index page, newest first |
| `GET` | `/captures/<stem>.jpg` | streamed JPEG, immutable cache |
| `DELETE` | `/api/captures/<stem>` | remove JPEG + sidecar, update index |
| `POST` | `/api/time` | browser sets the clock and/or the time zone (replaces the RTC) |
| `POST` | `/api/mode` | `{"mode":"quest"\|"free"}`, same as holding the shutter |
| `POST` | `/api/quests` | upload `quests.json`, reload the bank |
| `GET` | `/api/networks` | stored SSIDs, priorities, last error — never passwords |
| `POST` | `/api/networks` | add a profile `{ssid, pass, hidden}` |
| `DELETE` | `/api/networks/{ssid}` | forget a profile |
| `GET` | `/api/networks/scan` | nearby SSIDs + RSSI + auth mode, for the AP fallback page |
| `GET` | `/api/config` | current SSID/IP, fw version, card stats |

The capture **index** is the thing that makes this fast: append one line to
`/captures/index.jsonl` at capture time, and page through it. Only fall back to
a directory scan (slow, once) when the index is missing or shorter than the
files on the card.

## Milestones

Ordered so the hardware bring-up habits from Stage 2 still apply: radio first,
then API, then UI.

### O1 — Radio, profiles, time
`NetStore` (versioned JSON blob in NVS: add/remove/reorder), `QuestNetworkManager`
(scan → intersect → ordered connect with timeouts), AP fallback when nothing
works, browser-set clock. Serial only, no UI.
**Exit:** native tests cover profile parse/migrate and the candidate ordering; on
hardware the camera joins home, and after forgetting it, falls back to AP and
joins a phone hotspot.

### O2 — DeviceApi + index
`/api/status`, `/api/captures`, JPEG streaming, index maintenance, path
sanitizing, cache headers. Test with `curl` only.
**Exit:** `curl` pages through real captures and downloads a valid JPEG.

### O3 — The page
Single-file UI: quest, recent shots, capture detail, delete, download-all,
settings. Served from `/www`, fallback LittleFS, recovery page.
**Exit:** phone on the AP, no app, browses and downloads.

### O4 — Throughput + thumbnails
SD clock ladder, lazy loading, pagination size tuning. Thumbnails only if O3
feels slow: decode → scale → re-encode with `img_converters`, or capture a
second small frame.
**Exit:** a 100-shot gallery opens in a couple of seconds.

### O5 — Durability
Download-all as a browser-side ZIP (JSZip in the page — the device just serves
bytes), delete flow, `fsck`-style card check at boot, recovery page polish.
**Exit:** a backup can be taken from a phone with no computer involved.

### O6 — Optional vault (former sync-plan)
The server pulls from `/api/captures` over HTTP. Nothing in O1–O5 changes.

## Risks

| Risk | Mitigation |
|---|---|
| Single copy on the card | Download-all + card is portable FAT32; optional vault later. |
| Card corruption on power loss | Mount/close around every write; boot check; never format silently. |
| Serve/capture collision on SD | Single loop task serializes SD access. A long download can delay a shutter press; accepted in v1. |
| `WebServer` blocks the loop | Accept it, or move the server to its own FreeRTOS task after the UI works. |
| WiFi/server left on on battery | Web session ends after 10 min with no request; USB desk mode keeps it alive. See [power.md](power.md). |
| Directory scan cost | Index file, written at capture. |
| UI deleted from the card | LittleFS fallback + PROGMEM recovery page. |
| exFAT cards | Reformat FAT32 before use; document it. |
| Photos visible to anyone on the LAN | Fine for a personal device; add a token on mutating routes if it ever leaves the house. |

## Resolved decisions

1. **AP fallback timing.** Open the AP immediately after the candidate attempts
   fail. No grace period: the AP page has *Retry* and the serial console has
   `NET RETRY`, so waiting for a hotspot does not need a timeout.
2. **Profile priority.** Strict user order, with the last successful network
   promoted ahead of the list when it is visible. Deterministic and still
   self-tuning.
3. **Auth.** None in v1. The AP is WPA2-protected and the LAN is trusted; the
   device page never returns stored passwords. A token is a later hardening
   step.
4. **Thumbnails.** Deferred. The gallery lazy-loads full VGA JPEGs; add
   capture-time thumbnails if the measured gallery feels slow.
5. **Resolution.** VGA stays for v1. The index records `bytes`, so changing it
   later is a config change, not a schema change.
