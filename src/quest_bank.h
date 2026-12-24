#pragma once

#include <stddef.h>

#include "quest_store.h"

// Quest bank persistence. Reads SD -> LittleFS -> embedded, and writes a new
// bank with validation and an atomic rename so a bad upload cannot brick the
// quest rotation.

// Returns true when a file-backed bank was loaded. False means the embedded
// bank stays active (missing files are not an error worth failing over).
bool questBankLoad(QuestStore* quests);

// Validates `json`, writes it to SD (when mounted) or LittleFS, then applies it.
// On failure the previous bank stays active and `error` explains why.
bool questBankSave(QuestStore* quests, const char* json, size_t length,
                   char* error, size_t errorCapacity);

const char* questBankPath();
