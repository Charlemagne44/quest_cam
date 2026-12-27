#include <stdio.h>

#include <unity.h>

#include "config.h"

// Guards against hand-edited QC_FW_VERSION / QC_FW_BUILD drifting apart.
static void test_firmware_version_matches_build() {
  unsigned major = 0;
  unsigned minor = 0;
  unsigned patch = 0;
  char trailing = 0;
  const int fields =
      sscanf(QC_FW_VERSION, "%u.%u.%u%c", &major, &minor, &patch, &trailing);
  TEST_ASSERT_TRUE_MESSAGE(fields == 2 || fields == 3,
                           "QC_FW_VERSION must be X.Y or X.Y.Z");
  if (fields == 2) {
    patch = 0;
  }
  TEST_ASSERT_LESS_THAN_UINT(100, minor);
  TEST_ASSERT_LESS_THAN_UINT(100, patch);
  const unsigned expected = major * 10000u + minor * 100u + patch;
  TEST_ASSERT_EQUAL_UINT(expected, static_cast<unsigned>(QC_FW_BUILD));
}

void runVersionTests() {
  RUN_TEST(test_firmware_version_matches_build);
}
