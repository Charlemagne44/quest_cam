# Testing the onboard web server and UI

The device is the integration environment. Most of the risk in this feature is
in the ESP32 and the phone, not in the page's JavaScript:

- `WebServer` is single-threaded and the browser opens several sockets.
- The page depends on `streamFile()`, pre-gzipped assets, LittleFS/SD fallback,
  and cache headers (`src/static_files.cpp`).
- The gallery and ZIP export move real JPEGs through a router and a phone.
- Access-point mode changes the network the test is running over.

The suites therefore work in layers.

## 1. Fast, board-free checks

These run in CI on every pull request:

```bash
python3 -m pip install -r requirements-test.txt
python3 -m playwright install chromium
pytest tests/mock tests/ui -q --browser chromium
```

- `tests/mock` starts `tools/mock_device.py` and checks the contract itself.
- `tests/ui` drives the committed `data/www` page against that mock with
  Playwright, at a phone-sized viewport.

The mock is stdlib-only and implements the API in
[api-sketch.md](api-sketch.md): status, paginated captures, JPEG bytes, delete,
time, quests, networks, and the gzip/no-cache static route. It is a regression
harness for the page, **not** evidence that the firmware works.

Run the mock by hand to poke at the page:

```bash
python3 tools/mock_device.py --port 8000 --captures 100
# open http://127.0.0.1:8000/
```

Use `--ap` to exercise the access-point/captive-portal branch.

## 2. Device acceptance suite

This is the release gate. Plug in the board, put a test card in it, and point the
suite at its URL:

```bash
QUESTCAM_URL=http://questcam.local \
QUESTCAM_SERIAL=/dev/cu.usbmodem1101 \
pytest tests/device -q --allow-destructive
```

Or pass the options directly:

```bash
pytest tests/device \
  --device-url http://questcam.local \
  --device-serial /dev/cu.usbmodem1101 \
  --allow-destructive
```

Without `--device-url` the whole directory skips. A URL that is supplied but
unreachable is a failure, not a skip.

What it checks:

| File | Coverage |
|---|---|
| `test_static.py` | `/` and gzip wire bytes, `no-cache`, favicon, 404, encoded traversal, backslash/colon/NUL rejection |
| `test_status.py` | full status schema, config, index readiness |
| `test_gallery.py` | paging cursor, limit clamp, JPEG magic/`Content-Length`, immutable cache, delete flow |
| `test_time_and_quests.py` | browser clock writes, implausible epochs, quest get/invalid replace/round-trip |
| `test_networks.py` | no password leakage, scan rows, validation without mutation, captive-portal probes in AP mode |
| `test_readonly_smoke.py` | five-request flash-day check |

The gallery tests work over Wi-Fi alone if the card already has photos. The
`one_capture` fixture uses the serial console to press `SHOT` only when the card
is empty. Serial defaults to the first Espressif/USB modem port; override it with
`--device-serial`.

`--allow-destructive` is required for tests that delete a capture, rewrite the
quest bank, or move the clock. Use a test card, not the card with the photos you
care about.

## 3. Browser suite against the real device

The same Playwright tests can target the camera:

```bash
python3 -m playwright install webkit
pytest tests/ui -q --browser webkit \
  --ui-url http://questcam.local --allow-destructive
```

This is where the interesting failures show up:

- the page plus six images over a single-threaded server,
- `Download all` on a slow card,
- the lightbox download attribute,
- delete followed by a count refresh,
- Wi-Fi list and scan,
- the 320 px layout.

Keep a Playwright trace for failures:

```bash
pytest tests/ui -q --ui-url http://questcam.local --tracing retain-on-failure
```

The default browser context is a 390×844 touch viewport. `--browser webkit`
mimics mobile Safari, but it is still not a real phone; run the manual gate
below before shipping.

## 4. Fault injection

These need hands, not assertions:

1. **No SD card.** Boot without a card. `/api/status` should report
   `card.mounted: false`; the page should load and explain the state; the
   recovery page should still be reachable.
2. **No UI on either filesystem.** Remove `/www/index.html` from the card and
   the LittleFS image (or flash a filesystem built without it). `GET /` should
   return the compiled recovery page (`src/web/recovery_page.h`).
3. **Access-point fallback.** `NET CLEAR` on serial, reboot, join
   `QuestCam-XXXX` with the OLED password (or scan the OLED QR), and open
   `http://192.168.4.1/`. Check that the OS captive portal opens the page.
   To test AP mode without erasing saved profiles, run `NET AP`; `NET RETRY`
   drops the AP and reconnects to the stored networks.
4. **Wrong Wi-Fi password.** Add a profile with a typo. Confirm the page reports
   the failure and does not keep retrying it for 25 seconds.
5. **Slow/full card.** Fill the card or raise the SD clock; confirm gallery
   paging and download-all still complete.
6. **Cold start.** Power-cycle while the browser is open. Reload should recover
   without a stale service worker or cached HTML.

## Manual release checklist

Automation cannot prove these:

- Join the AP from a real iPhone and a real Android phone, using the OLED
  password and QR code, and confirm the captive portal opens.
- Booting with a saved network in range should leave the quest visible (no
  startup QR). Type `QR` on serial: scan the OLED QR code with iOS and Android,
  confirm it opens `http://<ip>/`, and that it disappears after 10 seconds (or
  after a capture). In AP mode, confirm the QR and credentials stay readable
  for 15 seconds and `QR` on serial re-displays the current connection screen.
- `questcam.local` on Apple/Windows; use the IP on Android if `.local` does not
  resolve.
- Client isolation: confirm phone and camera can actually talk on the home SSID.
- Download all with 100+ photos on a phone. Watch memory: the page holds every
  JPEG and the whole ZIP in memory before the download starts.
- Gallery load time and RSSI at the edge of the room.
- Long-press/USB web session and the Stage 4 sleep timeout.
- Two browser tabs open at once; the single-threaded server should queue rather
  than drop requests.

## CI

`.github/workflows/ci.yml` runs two jobs:

- `build-and-test`: firmware, LittleFS, asset freshness, native unit tests.
- `ui-tests`: mock contract tests and the Playwright suite on Chromium.

The device suite is intentionally not in CI; it needs hardware and a card.
