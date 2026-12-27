#pragma once

#include <stddef.h>

// Pure QR payload builders for the OLED connection screens. No Arduino or
// display dependencies so host tests can cover escaping and URL validation.

namespace questcam {

// Longest URL we ever build: "http://255.255.255.255/" (22 bytes) plus NUL.
constexpr size_t kQrUrlPayloadMax = 32;

// AP join payloads are short (about 43 bytes for the default QuestCam names),
// but escaped SSID/password bytes can double. Keep generous headroom.
constexpr size_t kQrWifiPayloadMax = 128;

// WIFI:T:WPA;S:<escaped ssid>;P:<escaped password>;;
// Escapes \, ;, ,, :, and " with a leading backslash per the common Wi-Fi QR
// format. Returns false on invalid input or if `out` is too small.
bool buildWifiJoinPayload(const char* ssid, const char* password, char* out,
                          size_t capacity);

// http://<ip>/ for a dotted-quad IPv4 address. Rejects malformed addresses and
// short buffers.
bool buildUrlPayload(const char* ip, char* out, size_t capacity);

// http://192.168.4.1/ — the camera's SoftAP address.
bool buildApUrlPayload(char* out, size_t capacity);

}  // namespace questcam
