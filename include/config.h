#pragma once

// Build-time device configuration. Override any of these with -D flags in
// platformio.ini when the camera lives somewhere other than the US.

// mDNS hostname and the name shown in the UI.
#define QC_HOSTNAME "questcam"

// Regulatory domain for 2.4 GHz channels 1-13. Must match where the camera is
// used; the radio refuses some channels otherwise.
#define QC_WIFI_COUNTRY "US"

// Access-point fallback: "QuestCam-XXXX" / "questcamXXXX", derived from the MAC.
#define QC_AP_PREFIX "QuestCam"
#define QC_AP_PASSWORD_PREFIX "questcam"

// Inactivity timeout before entering deep sleep (milliseconds). Default: 5 min.
#ifndef QC_IDLE_TIMEOUT_MS
#define QC_IDLE_TIMEOUT_MS (5UL * 60UL * 1000UL)
#endif

// Human-readable firmware label shown in the web UI and /api/status.
#ifndef QC_FW_VERSION
#define QC_FW_VERSION "3.5"
#endif

// Monotonic build number used by OTA to decide whether a remote image is newer.
// Bump this whenever you publish a firmware.bin for the update host.
#ifndef QC_FW_BUILD
#define QC_FW_BUILD 35
#endif
