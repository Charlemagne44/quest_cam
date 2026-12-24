#pragma once

#include <WebServer.h>
#include <stddef.h>

// Serves the web UI: SD /www first (user-updatable without a reflash), then the
// LittleFS copy that ships with the firmware, then a PROGMEM recovery page.

class StaticFiles {
 public:
  using ActivityCallback = void (*)();

  void setActivityCallback(ActivityCallback cb) { onActivity_ = cb; }

  // Handles the current request. Always returns true (it owns onNotFound).
  bool serve(WebServer& server);

 private:
  bool tryServe(WebServer& server, const char* filesystemPath,
                const char* logicalPath, bool gzip);

  ActivityCallback onActivity_ = nullptr;
};
