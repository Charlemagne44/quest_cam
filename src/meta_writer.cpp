#include "meta_writer.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <SD.h>

size_t MetaWriter::writeToBuffer(const CaptureMeta& meta, char* buffer,
                                 size_t capacity) const {
  if (buffer == nullptr || capacity == 0) {
    return 0;
  }

  JsonDocument doc;
  doc["quest_id"] = meta.questId ? meta.questId : "";
  doc["prompt"] = meta.prompt ? meta.prompt : "";
  doc["captured_at"] = meta.capturedAt ? meta.capturedAt : "";
  doc["image"] = meta.image ? meta.image : "";
  doc["time_source"] = meta.timeSource ? meta.timeSource : "virtual";
  doc["bytes"] = meta.bytes;
  doc["synced"] = meta.synced;

  const size_t written = serializeJson(doc, buffer, capacity);
  if (written == 0 || written >= capacity) {
    return 0;
  }
  return written;
}

bool MetaWriter::writeToFile(const CaptureMeta& meta,
                             const char* metaPath) const {
  if (metaPath == nullptr || metaPath[0] == '\0') {
    Serial.println("MetaWriter: empty sidecar path");
    return false;
  }

  char json[448];
  const size_t n = writeToBuffer(meta, json, sizeof(json));
  if (n == 0) {
    Serial.println("MetaWriter: serialize failed");
    return false;
  }

  File file = SD.open(metaPath, FILE_WRITE);
  if (!file) {
    Serial.printf("MetaWriter: could not open %s\n", metaPath);
    return false;
  }
  const size_t written =
      file.write(reinterpret_cast<const uint8_t*>(json), n);
  file.close();

  if (written != n) {
    Serial.printf("MetaWriter: short sidecar write %u of %u to %s\n",
                  static_cast<unsigned>(written), static_cast<unsigned>(n),
                  metaPath);
    return false;
  }
  Serial.printf("MetaWriter: wrote %s (%u bytes)\n", metaPath,
                static_cast<unsigned>(n));
  return true;
}

bool MetaWriter::writeStub(const CaptureMeta& meta, const char* metaPath) const {
  char json[448];
  const size_t n = writeToBuffer(meta, json, sizeof(json));
  if (n == 0) {
    Serial.println("MetaWriter: serialize failed");
    return false;
  }
  Serial.printf("MetaWriter: would write %s\n", metaPath ? metaPath : "(null)");
  Serial.println(json);
  return true;
}
