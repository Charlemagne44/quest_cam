#pragma once

// Copy this file to include/secrets.h (gitignored) and fill in a 2.4 GHz
// network. Used by the bringup_wifi sketch and as a bench-time fallback for the
// product firmware. The real firmware stores networks in NVS, provisioned from
// the serial console or the web UI.

#define QC_WIFI_SSID "YourNetwork"
#define QC_WIFI_PASS "YourPassphrase"
