#include "static_files.h"

#include <LittleFS.h>
#include <SD.h>

#include <stdio.h>
#include <string.h>

#include "path_safety.h"
#include "web/recovery_page.h"

namespace {

constexpr size_t kPathMax = questcam::kMaxStaticPathBytes + 16;

}  // namespace

bool StaticFiles::serve(WebServer& server) {
  if (onActivity_ != nullptr) {
    onActivity_();
  }
  const String uri = server.uri();
  char logical[questcam::kMaxStaticPathBytes + 1];
  if (!questcam::sanitizeStaticPath(uri.c_str(), logical, sizeof(logical))) {
    server.send(400, F("text/plain"), F("Bad path"));
    return true;
  }

  const bool gzip = server.header("Accept-Encoding").indexOf("gzip") >= 0;
  char fsPath[kPathMax];
  snprintf(fsPath, sizeof(fsPath), "/www%s", logical);

  if (gzip && tryServe(server, fsPath, logical, true)) {
    return true;
  }
  if (tryServe(server, fsPath, logical, false)) {
    return true;
  }

  if (strcmp(logical, "/index.html") == 0) {
    server.send(200, F("text/html"), kRecoveryPage);
    return true;
  }
  if (strcmp(logical, "/favicon.ico") == 0) {
    server.send(204);
    return true;
  }

  server.send(404, F("text/plain"), F("Not found"));
  return true;
}

bool StaticFiles::tryServe(WebServer& server, const char* filesystemPath,
                           const char* logicalPath, bool gzip) {
  char candidate[kPathMax + 4];
  if (gzip) {
    snprintf(candidate, sizeof(candidate), "%s.gz", filesystemPath);
  } else {
    snprintf(candidate, sizeof(candidate), "%s", filesystemPath);
  }

  File file = SD.open(candidate, FILE_READ);
  if (!file) {
    file = LittleFS.open(candidate, FILE_READ);
  }
  if (!file) {
    return false;
  }

  server.sendHeader(F("Cache-Control"), F("no-cache"));
  // No Content-Encoding here: WebServer::streamFile() adds it when the file
  // name ends in ".gz" and the content type is not itself a gzip type. Setting
  // it here too would emit the header twice.
  server.streamFile(file, questcam::contentTypeForPath(logicalPath));
  file.close();
  return true;
}
