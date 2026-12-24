#pragma once

// Minimal Arduino shim for native (host) tests. Only what quest_store.cpp
// touches: a Serial object with printf/println.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct SerialStub {
  template <typename... Args>
  void printf(const char* format, Args... args) {
    std::printf(format, args...);
  }
  void println(const char* text) { std::printf("%s\n", text); }
};

extern SerialStub Serial;

#define F(text) (text)
