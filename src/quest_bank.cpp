#include "quest_bank.h"

#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#include <SD.h>
#include <stdlib.h>
#include <string.h>

namespace {

constexpr const char* kBankPath = "/quests/quests.json";
constexpr const char* kTempPath = "/quests/quests.json.tmp";
constexpr size_t kBankMaxBytes = 64 * 1024;

bool copyString(char* destination, size_t capacity, const char* source) {
  if (destination == nullptr || capacity == 0 || source == nullptr) {
    return false;
  }
  size_t i = 0;
  for (; source[i] != '\0' && i + 1 < capacity; ++i) {
    destination[i] = source[i];
  }
  destination[i] = '\0';
  return true;
}

bool sdMounted() { return SD.cardType() != CARD_NONE; }

fs::FS& targetFilesystem() { return sdMounted() ? static_cast<fs::FS&>(SD) : static_cast<fs::FS&>(LittleFS); }

bool loadFromFilesystem(fs::FS& filesystem, QuestStore* quests) {
  File file = filesystem.open(kBankPath, FILE_READ);
  if (!file || file.isDirectory()) {
    return false;
  }
  const size_t size = file.size();
  if (size == 0 || size > kBankMaxBytes) {
    file.close();
    return false;
  }
  char* buffer = static_cast<char*>(malloc(size + 1));
  if (buffer == nullptr) {
    file.close();
    return false;
  }
  const size_t read = file.readBytes(buffer, size);
  file.close();
  if (read != size) {
    free(buffer);
    return false;
  }
  buffer[read] = '\0';
  const bool loaded = quests->loadFromJson(buffer, read);
  free(buffer);
  return loaded;
}

}  // namespace

const char* questBankPath() { return kBankPath; }

bool questBankLoad(QuestStore* quests) {
  if (quests == nullptr) {
    return false;
  }
  if (sdMounted() && loadFromFilesystem(SD, quests)) {
    Serial.println(F("QuestBank: loaded from SD"));
    return true;
  }
  if (loadFromFilesystem(LittleFS, quests)) {
    Serial.println(F("QuestBank: loaded from LittleFS"));
    return true;
  }
  Serial.println(F("QuestBank: no override found — using embedded bank"));
  return false;
}

bool questBankSave(QuestStore* quests, const char* json, size_t length,
                   char* error, size_t errorCapacity) {
  if (quests == nullptr || json == nullptr || length == 0) {
    copyString(error, errorCapacity, "empty quest bank");
    return false;
  }
  if (length > kBankMaxBytes) {
    copyString(error, errorCapacity, "quest bank too large");
    return false;
  }

  // Validate before touching the filesystem, in a throwaway store.
  {
    QuestStore scratch;
    if (!scratch.loadFromJson(json, length)) {
      copyString(error, errorCapacity, "invalid quest JSON");
      return false;
    }
  }

  fs::FS& filesystem = targetFilesystem();
  if (!filesystem.exists("/quests") && !filesystem.mkdir("/quests")) {
    copyString(error, errorCapacity, "cannot create /quests");
    return false;
  }

  File file = filesystem.open(kTempPath, FILE_WRITE);
  if (!file) {
    copyString(error, errorCapacity, "cannot open temp file");
    return false;
  }
  const size_t written =
      file.write(reinterpret_cast<const uint8_t*>(json), length);
  file.close();
  if (written != length) {
    filesystem.remove(kTempPath);
    copyString(error, errorCapacity, "short write");
    return false;
  }

  filesystem.remove(kBankPath);
  if (!filesystem.rename(kTempPath, kBankPath)) {
    copyString(error, errorCapacity, "rename failed");
    return false;
  }

  if (!quests->loadFromJson(json, length)) {
    copyString(error, errorCapacity, "reload failed");
    return false;
  }
  Serial.printf("QuestBank: saved %u bytes to %s\n",
                static_cast<unsigned>(length), kBankPath);
  return true;
}
