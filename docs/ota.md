# Remote firmware updates (OTA)

The camera can pull a newer **app** image from a URL you configure in Settings.
Nothing is flashed until you confirm **Install update** in the web UI.

Empty update source = OTA off. There is no vendor cloud and no push channel.

## Host layout

Serve two static files under a base URL (for example
`https://updates.example.com/questcam`, or GitHub Releases at
`https://github.com/<owner>/<repo>/releases/latest/download`):

| Path | Role |
|---|---|
| `{base}/manifest.json` | Version metadata the camera fetches on check |
| firmware `.bin` | Absolute or base-relative URL named in the manifest |

App-only OTA uses the board's existing dual-OTA partitions (`app0` / `app1` on
the 8 MB table). **LittleFS is not rewritten.** Web UI or quest-bank changes still
need SD `/www` (or `/quests`) or a USB `pio run -t uploadfs`.

## `manifest.json`

```json
{
  "build": 10600,
  "version": "1.6",
  "url": "https://updates.example.com/questcam/v1.6/firmware.bin",
  "sha256": "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef",
  "size": 1234567
}
```

| Field | Rules |
|---|---|
| `build` | Monotonic uint; camera updates only when `build > QC_FW_BUILD` |
| `version` | Human label (shown in the UI); keep in sync with `QC_FW_VERSION` when you cut a release |
| `url` | Absolute `http(s)://…` or path relative to the configured base |
| `sha256` | 64 lowercase/uppercase hex digits of the **exact** `.bin` bytes |
| `size` | Byte length of that `.bin`; must match `Content-Length` when the host sends one |

Publish the PlatformIO app image (`.pio/build/seeed_xiao_esp32s3/firmware.bin`),
not the Wokwi merged full-flash image.

## Camera behavior

1. Optionally Save a base URL in Settings (stored in NVS `qc_upd`). Empty
   saved source turns off the automatic STA check.
2. **Check now** uses the URL currently in the Settings field, even if it has
   not been saved yet. When STA becomes **online**, the camera checks the saved
   source only. Either path GETs `{base}/manifest.json`. If that HTTPS check
   panics, the next boot skips the automatic check so the camera stays reachable.
3. If `build` is newer, state becomes `available` (OLED toast + Settings panel).
4. **Install update** downloads the bin, verifies size + SHA-256 while writing the
   inactive OTA slot, then reboots. Failures leave the running image intact.

HTTPS uses TLS without certificate pinning in v1 (`setInsecure`). Prefer HTTPS on
a host you control; HTTP on a trusted LAN is allowed.

## Releasing a build

Automated releases go through [`.github/workflows/release-firmware.yml`](../.github/workflows/release-firmware.yml).

1. Cut a tag `vX.Y` or `vX.Y.Z` (for example `v1.6`) and push it, or run the
   workflow manually with `version` such as `1.6`.
2. The workflow builds `.pio/build/seeed_xiao_esp32s3/firmware.bin` with
   `-D` overrides so the binary embeds that version and build, writes
   `manifest.json`, and attaches both files to the GitHub Release when the tag
   exists. The build is rejected if it is older than the default
   `QC_FW_BUILD` in `include/config.h`.
3. **Optional custom OTA host:** configure these repository Actions variables
   and secret to also push releases to a self-hosted endpoint:
   - `vars.FIRMWARE_BASE_URL` — public base URL used in `manifest.json`
     (`{base}/v{version}/firmware.bin`); defaults to the GitHub Release asset
     URL when unset.
   - `vars.FIRMWARE_UPLOAD_URL` — optional HTTP `POST` upload endpoint.
   - `secrets.FIRMWARE_UPLOAD_TOKEN` — bearer token required when
     `FIRMWARE_UPLOAD_URL` is set.

`BUILD` is `MAJOR*10000 + MINOR*100 + PATCH` (`PATCH` defaults to 0). `v1.6`
therefore publishes build `10600`, which is newer than the source-tree default
`QC_FW_BUILD` of `10500` (`1.5`). `MINOR` and `PATCH` must stay in `0–99` so
the mapping remains unique and strictly increasing with version. The camera
installs only when `manifest.build > QC_FW_BUILD`.

For a local or self-hosted publish without the workflow:

1. Bump `QC_FW_VERSION` / `QC_FW_BUILD` in [`include/config.h`](../include/config.h)
   keeping `BUILD = MAJOR*10000 + MINOR*100 + PATCH` (or pass matching `-D`
   overrides in `platformio.ini`), then run `python3 tools/check_version.py`.
2. `pio run -e seeed_xiao_esp32s3`
3. `sha256sum .pio/build/seeed_xiao_esp32s3/firmware.bin`
4. Upload the bin + an updated `manifest.json` to your host.

## Recovery

USB serial flash (`pio run -t upload`) still replaces the running app if an OTA
image misbehaves. Keep that cable path for sealed units.
