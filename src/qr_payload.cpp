#include "qr_payload.h"

#include <string.h>

namespace questcam {
namespace {

bool appendChar(char* out, size_t capacity, size_t& length, char c) {
  if (out == nullptr || length + 1 >= capacity) {
    return false;
  }
  out[length++] = c;
  out[length] = '\0';
  return true;
}

bool appendText(char* out, size_t capacity, size_t& length, const char* text) {
  if (text == nullptr) {
    return false;
  }
  for (const char* p = text; *p != '\0'; ++p) {
    if (!appendChar(out, capacity, length, *p)) {
      return false;
    }
  }
  return true;
}

bool appendWifiEscaped(char* out, size_t capacity, size_t& length,
                       const char* text) {
  if (text == nullptr) {
    return false;
  }
  for (const char* p = text; *p != '\0'; ++p) {
    switch (*p) {
      case '\\':
      case ';':
      case ',':
      case ':':
      case '"':
        if (!appendChar(out, capacity, length, '\\')) {
          return false;
        }
        break;
      default:
        break;
    }
    if (!appendChar(out, capacity, length, *p)) {
      return false;
    }
  }
  return true;
}

bool isValidIpv4(const char* ip) {
  if (ip == nullptr || ip[0] == '\0') {
    return false;
  }
  int octets = 0;
  const char* p = ip;
  while (*p != '\0') {
    if (octets >= 4) {
      return false;
    }
    int digits = 0;
    int value = 0;
    while (*p >= '0' && *p <= '9') {
      if (digits >= 3) {
        return false;
      }
      value = value * 10 + (*p - '0');
      ++digits;
      ++p;
    }
    if (digits == 0 || value > 255) {
      return false;
    }
    ++octets;
    if (*p == '\0') {
      break;
    }
    if (*p != '.') {
      return false;
    }
    ++p;
    if (*p == '\0') {
      return false;
    }
  }
  return octets == 4;
}

}  // namespace

bool buildWifiJoinPayload(const char* ssid, const char* password, char* out,
                          size_t capacity) {
  if (out != nullptr && capacity > 0) {
    out[0] = '\0';
  }
  if (out == nullptr || capacity == 0 || ssid == nullptr || ssid[0] == '\0' ||
      password == nullptr) {
    return false;
  }
  size_t length = 0;
  if (!appendText(out, capacity, length, "WIFI:T:WPA;S:") ||
      !appendWifiEscaped(out, capacity, length, ssid) ||
      !appendText(out, capacity, length, ";P:") ||
      !appendWifiEscaped(out, capacity, length, password) ||
      !appendText(out, capacity, length, ";;")) {
    out[0] = '\0';
    return false;
  }
  return true;
}

bool buildUrlPayload(const char* ip, char* out, size_t capacity) {
  if (out != nullptr && capacity > 0) {
    out[0] = '\0';
  }
  if (out == nullptr || capacity == 0 || !isValidIpv4(ip)) {
    return false;
  }
  size_t length = 0;
  if (!appendText(out, capacity, length, "http://") ||
      !appendText(out, capacity, length, ip) ||
      !appendChar(out, capacity, length, '/')) {
    out[0] = '\0';
    return false;
  }
  return true;
}

bool buildApUrlPayload(char* out, size_t capacity) {
  return buildUrlPayload("192.168.4.1", out, capacity);
}

}  // namespace questcam
