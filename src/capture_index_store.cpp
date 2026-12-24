#include "capture_index_store.h"

#include <ArduinoJson.h>
#include <string.h>

namespace {

constexpr const char* kCaptureDir = "/captures";
constexpr const char* kIndexPath = "/captures/index.jsonl";
constexpr const char* kTempPath = "/captures/index.jsonl.tmp";
constexpr size_t kSidecarMax = 512;

bool endsWith(const char* text, const char* suffix) {
  if (text == nullptr || suffix == nullptr) {
    return false;
  }
  const size_t textLength = strlen(text);
  const size_t suffixLength = strlen(suffix);
  if (suffixLength > textLength) {
    return false;
  }
  return strcmp(text + textLength - suffixLength, suffix) == 0;
}

const char* basenameOf(const char* path) {
  if (path == nullptr) {
    return "";
  }
  const char* slash = strrchr(path, '/');
  return slash == nullptr ? path : slash + 1;
}

void copyString(char* destination, size_t capacity, const char* source) {
  if (destination == nullptr || capacity == 0) {
    return;
  }
  if (source == nullptr) {
    destination[0] = '\0';
    return;
  }
  size_t i = 0;
  while (source[i] != '\0' && i + 1 < capacity) {
    destination[i] = source[i];
    ++i;
  }
  destination[i] = '\0';
}

// Reader adapter for questcam::pageIndex over the index file.
struct FileReader {
  char buffer[questcam::kIndexLineMax + 1];
  File file;
};

bool fileReset(void* context) {
  FileReader* reader = static_cast<FileReader*>(context);
  if (reader->file) {
    reader->file.close();
  }
  reader->file = SD.open(kIndexPath, FILE_READ);
  return static_cast<bool>(reader->file);
}

bool fileNext(void* context, const char*& line, size_t& length) {
  FileReader* reader = static_cast<FileReader*>(context);
  if (!reader->file) {
    return false;
  }
  size_t count = reader->file.readBytesUntil(
      '\n', reader->buffer, questcam::kIndexLineMax);
  if (count == 0) {
    return false;
  }
  if (count > 0 && reader->buffer[count - 1] == '\r') {
    --count;
  }
  reader->buffer[count] = '\0';
  line = reader->buffer;
  length = count;
  return count > 0;
}

}  // namespace

void CaptureIndexStore::setError(const char* text) {
  copyString(error_, sizeof(error_), text);
}

bool CaptureIndexStore::begin() {
  ready_ = SD.cardType() != CARD_NONE;
  if (!ready_) {
    setError("no card");
    return false;
  }
  error_[0] = '\0';
  if (!SD.exists(kIndexPath)) {
    Serial.println(F("CaptureIndex: index missing — rebuilding"));
    rebuild();
  } else {
    count_ = countLines();
  }
  Serial.printf("CaptureIndex: %u entries\n", static_cast<unsigned>(count_));
  return true;
}

size_t CaptureIndexStore::countLines() {
  File file = SD.open(kIndexPath, FILE_READ);
  if (!file) {
    return 0;
  }
  char buffer[questcam::kIndexLineMax + 1];
  size_t lines = 0;
  while (file.available()) {
    const size_t count = file.readBytesUntil('\n', buffer, questcam::kIndexLineMax);
    if (count == 0) {
      break;
    }
    lines += 1;
  }
  file.close();
  return lines;
}

bool CaptureIndexStore::append(const questcam::CaptureIndexEntry& entry) {
  if (!ready_) {
    setError("no card");
    return false;
  }
  char line[questcam::kIndexLineMax];
  const size_t length = questcam::formatIndexLine(entry, line, sizeof(line));
  if (length == 0) {
    setError("entry too large");
    return false;
  }

  File file = SD.open(kIndexPath, FILE_APPEND);
  if (!file) {
    setError("index open failed");
    return false;
  }
  const size_t written = file.write(reinterpret_cast<const uint8_t*>(line), length);
  file.close();
  if (written != length) {
    setError("short index write");
    return false;
  }
  ++count_;
  return true;
}

size_t CaptureIndexStore::page(size_t limit, const char* before,
                               questcam::CapturePage& out) {
  if (!ready_) {
    out.count = 0;
    out.next[0] = '\0';
    return 0;
  }
  FileReader context;
  questcam::IndexReader reader{&context, fileReset, fileNext};
  return questcam::pageIndex(reader, limit, before, out);
}

bool CaptureIndexStore::remove(const char* id) {
  if (!ready_ || id == nullptr || id[0] == '\0') {
    return false;
  }

  File input = SD.open(kIndexPath, FILE_READ);
  if (!input) {
    setError("index open failed");
    return false;
  }
  File output = SD.open(kTempPath, FILE_WRITE);
  if (!output) {
    input.close();
    setError("temp open failed");
    return false;
  }

  char buffer[questcam::kIndexLineMax + 1];
  bool removed = false;
  while (input.available()) {
    const size_t count = input.readBytesUntil('\n', buffer, questcam::kIndexLineMax);
    if (count == 0) {
      break;
    }
    buffer[count] = '\0';
    questcam::CaptureIndexEntry entry;
    if (questcam::parseIndexLine(buffer, count, entry) &&
        strcmp(entry.id, id) == 0) {
      removed = true;
      continue;
    }
    output.write(reinterpret_cast<const uint8_t*>(buffer), count);
    output.write(static_cast<uint8_t>('\n'));
  }
  output.close();
  input.close();

  if (!removed) {
    SD.remove(kTempPath);
    return false;
  }

  SD.remove(kIndexPath);
  if (!SD.rename(kTempPath, kIndexPath)) {
    setError("index rename failed");
    return false;
  }
  if (count_ > 0) {
    --count_;
  }
  return true;
}

bool CaptureIndexStore::parseSidecarFile(
    File& file, const char* basename, questcam::CaptureIndexEntry& out) {
  char buffer[kSidecarMax + 1];
  const size_t count = file.readBytes(buffer, kSidecarMax);
  if (count == 0) {
    return false;
  }
  buffer[count] = '\0';

  JsonDocument doc;
  if (deserializeJson(doc, buffer, count)) {
    return false;
  }

  memset(&out, 0, sizeof(out));
  copyString(out.questId, sizeof(out.questId), doc["quest_id"] | "");
  copyString(out.prompt, sizeof(out.prompt), doc["prompt"] | "");
  copyString(out.capturedAt, sizeof(out.capturedAt), doc["captured_at"] | "");
  copyString(out.timeSource, sizeof(out.timeSource), doc["time_source"] | "");
  out.bytes = doc["bytes"] | static_cast<uint32_t>(file.size());

  // basename is "capture_YYYYMMDD_NNNNNN.json"; strip the extension.
  copyString(out.id, sizeof(out.id), basename);
  char* dot = strrchr(out.id, '.');
  if (dot != nullptr) {
    *dot = '\0';
  }
  return out.id[0] != '\0';
}

size_t CaptureIndexStore::rebuild() {
  if (!ready_) {
    return 0;
  }

  File directory = SD.open(kCaptureDir, FILE_READ);
  if (!directory) {
    setError("no captures dir");
    return 0;
  }
  File output = SD.open(kTempPath, FILE_WRITE);
  if (!output) {
    directory.close();
    setError("temp open failed");
    return 0;
  }

  size_t entries = 0;
  File entry = directory.openNextFile();
  while (entry) {
    if (entry.isDirectory()) {
      entry.close();
      entry = directory.openNextFile();
      continue;
    }
    const char* name = basenameOf(entry.name());
    if (!endsWith(name, ".json")) {
      entry.close();
      entry = directory.openNextFile();
      continue;
    }

    questcam::CaptureIndexEntry record;
    if (parseSidecarFile(entry, name, record)) {
      char line[questcam::kIndexLineMax];
      const size_t length =
          questcam::formatIndexLine(record, line, sizeof(line));
      if (length > 0) {
        output.write(reinterpret_cast<const uint8_t*>(line), length);
        ++entries;
      }
    }
    entry.close();
    entry = directory.openNextFile();
  }

  output.close();
  directory.close();

  SD.remove(kIndexPath);
  if (!SD.rename(kTempPath, kIndexPath)) {
    setError("index rename failed");
    return 0;
  }
  count_ = entries;
  Serial.printf("CaptureIndex: rebuilt %u entries\n",
                static_cast<unsigned>(entries));
  return entries;
}
