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
// Keep this aligned with the release this source tree will ship as (without
// the leading "v"): "1.5" corresponds to tag v1.5. The release workflow
// overrides it per tag.
#ifndef QC_FW_VERSION
#define QC_FW_VERSION "1.5"
#endif

// Monotonic build number used by OTA to decide whether a remote image is newer.
// It must equal MAJOR*10000 + MINOR*100 + PATCH for QC_FW_VERSION (MINOR and
// PATCH 0-99), so 1.5.0 -> 10500. Bump both together when publishing a build;
// tools/check_version.py enforces the mapping.
#ifndef QC_FW_BUILD
#define QC_FW_BUILD 10500
#endif
