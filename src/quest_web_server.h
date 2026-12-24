#pragma once

#include <Arduino.h>
#include <WebServer.h>

// WebServer serves one connection at a time and holds one that has not sent a
// request for up to HTTP_MAX_DATA_WAIT (5 s, not configurable). Browsers open
// spare connections they may never use, and each one stalled every request
// queued behind it. This drops such a connection as soon as another client is
// waiting.

class QuestWebServer : public WebServer {
 public:
  using WebServer::WebServer;

  void handleClient() override {
    if (_currentStatus == HC_WAIT_READ && !_currentClient.available() &&
        millis() - _statusChange >= kIdleGraceMs && _server.hasClient()) {
      _currentClient.stop();
    }
    WebServer::handleClient();
  }

 private:
  static constexpr uint32_t kIdleGraceMs = 250;
};
