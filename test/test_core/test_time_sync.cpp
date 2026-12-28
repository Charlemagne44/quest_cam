#include <stdint.h>

#include <unity.h>

#include "time_sync_policy.h"

// Boot-time network time-sync policy: link/NTP state machine and deadline.

using namespace questcam;

static void test_boot_sync_disabled_without_profiles() {
  BootTimeSyncPolicy policy;
  policy.begin(false, 1000);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BootSyncState::Disabled),
                        static_cast<int>(policy.state()));
  TEST_ASSERT_FALSE(policy.active());
  TEST_ASSERT_TRUE(policy.finished());

  // Even a later connection must not re-enable a disabled boot policy.
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BootSyncState::Disabled),
                        static_cast<int>(policy.update(BootLinkState::Online, 2000)));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BootSyncState::Disabled),
                        static_cast<int>(policy.markSynced()));
}

static void test_boot_sync_waits_for_link_then_ntp() {
  BootTimeSyncPolicy policy;
  policy.begin(true, 1000);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BootSyncState::WaitingLink),
                        static_cast<int>(policy.state()));
  TEST_ASSERT_TRUE(policy.active());

  TEST_ASSERT_EQUAL_INT(
      static_cast<int>(BootSyncState::WaitingLink),
      static_cast<int>(policy.update(BootLinkState::Offline, 1200)));
  TEST_ASSERT_EQUAL_INT(
      static_cast<int>(BootSyncState::WaitingLink),
      static_cast<int>(policy.update(BootLinkState::Connecting, 1400)));

  TEST_ASSERT_EQUAL_INT(
      static_cast<int>(BootSyncState::WaitingNtp),
      static_cast<int>(policy.update(BootLinkState::Online, 1600)));
  TEST_ASSERT_TRUE(policy.active());

  TEST_ASSERT_EQUAL_INT(static_cast<int>(BootSyncState::Synced),
                        static_cast<int>(policy.markSynced()));
  TEST_ASSERT_TRUE(policy.synced());
  TEST_ASSERT_TRUE(policy.finished());
  TEST_ASSERT_FALSE(policy.active());
}

static void test_boot_sync_fails_fast_when_link_unavailable() {
  BootTimeSyncPolicy policy;
  policy.begin(true, 0);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BootSyncState::NoLink),
                        static_cast<int>(policy.update(BootLinkState::Failed, 500)));
  TEST_ASSERT_TRUE(policy.finished());
  TEST_ASSERT_FALSE(policy.synced());
}

static void test_boot_sync_fails_fast_when_ntp_unavailable() {
  BootTimeSyncPolicy policy;
  policy.begin(true, 0);
  policy.update(BootLinkState::Online, 100);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BootSyncState::NoNtp),
                        static_cast<int>(policy.markNtpFailed()));
  TEST_ASSERT_TRUE(policy.finished());
  TEST_ASSERT_FALSE(policy.synced());
}

static void test_boot_sync_enforces_deadline() {
  BootTimeSyncPolicy waitingLink;
  waitingLink.begin(true, 1000);
  TEST_ASSERT_EQUAL_INT(
      static_cast<int>(BootSyncState::WaitingLink),
      static_cast<int>(waitingLink.update(
          BootLinkState::Connecting, 1000 + kBootSyncDeadlineMs - 1)));
  TEST_ASSERT_EQUAL_INT(
      static_cast<int>(BootSyncState::NoLink),
      static_cast<int>(waitingLink.update(
          BootLinkState::Connecting, 1000 + kBootSyncDeadlineMs)));

  BootTimeSyncPolicy waitingNtp;
  waitingNtp.begin(true, 1000);
  waitingNtp.update(BootLinkState::Online, 2000);
  TEST_ASSERT_EQUAL_INT(
      static_cast<int>(BootSyncState::WaitingNtp),
      static_cast<int>(waitingNtp.update(
          BootLinkState::Online, 1000 + kBootSyncDeadlineMs - 1)));
  TEST_ASSERT_EQUAL_INT(
      static_cast<int>(BootSyncState::NoNtp),
      static_cast<int>(waitingNtp.update(
          BootLinkState::Online, 1000 + kBootSyncDeadlineMs)));
}

static void test_boot_sync_terminal_states_are_sticky() {
  BootTimeSyncPolicy synced;
  synced.begin(true, 0);
  synced.update(BootLinkState::Online, 100);
  synced.markSynced();
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BootSyncState::Synced),
                        static_cast<int>(synced.update(BootLinkState::Failed, 200)));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BootSyncState::Synced),
                        static_cast<int>(synced.markNtpFailed()));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BootSyncState::Synced),
                        static_cast<int>(synced.update(BootLinkState::Online, 40000)));

  BootTimeSyncPolicy noLink;
  noLink.begin(true, 0);
  noLink.update(BootLinkState::Failed, 100);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BootSyncState::NoLink),
                        static_cast<int>(noLink.markSynced()));
  TEST_ASSERT_EQUAL_INT(static_cast<int>(BootSyncState::NoLink),
                        static_cast<int>(noLink.update(BootLinkState::Online, 200)));
}

static void test_boot_sync_survives_millis_wraparound() {
  const uint32_t start = 0xFFFFFF00u;  // 256 ms before uint32_t wrap
  BootTimeSyncPolicy policy;
  policy.begin(true, start);
  policy.update(BootLinkState::Online, start + 10u);
  TEST_ASSERT_EQUAL_INT(
      static_cast<int>(BootSyncState::WaitingNtp),
      static_cast<int>(policy.update(
          BootLinkState::Online, start + kBootSyncDeadlineMs - 1u)));
  TEST_ASSERT_EQUAL_INT(
      static_cast<int>(BootSyncState::NoNtp),
      static_cast<int>(policy.update(
          BootLinkState::Online, start + kBootSyncDeadlineMs)));
}

static void test_boot_sync_state_names() {
  TEST_ASSERT_EQUAL_STRING(
      "disabled",
      BootTimeSyncPolicy::stateName(BootSyncState::Disabled));
  TEST_ASSERT_EQUAL_STRING(
      "waiting-link",
      BootTimeSyncPolicy::stateName(BootSyncState::WaitingLink));
  TEST_ASSERT_EQUAL_STRING(
      "waiting-ntp",
      BootTimeSyncPolicy::stateName(BootSyncState::WaitingNtp));
  TEST_ASSERT_EQUAL_STRING("synced",
                           BootTimeSyncPolicy::stateName(BootSyncState::Synced));
  TEST_ASSERT_EQUAL_STRING("no-link",
                           BootTimeSyncPolicy::stateName(BootSyncState::NoLink));
  TEST_ASSERT_EQUAL_STRING("no-ntp",
                           BootTimeSyncPolicy::stateName(BootSyncState::NoNtp));
}

void runTimeSyncTests() {
  RUN_TEST(test_boot_sync_disabled_without_profiles);
  RUN_TEST(test_boot_sync_waits_for_link_then_ntp);
  RUN_TEST(test_boot_sync_fails_fast_when_link_unavailable);
  RUN_TEST(test_boot_sync_fails_fast_when_ntp_unavailable);
  RUN_TEST(test_boot_sync_enforces_deadline);
  RUN_TEST(test_boot_sync_terminal_states_are_sticky);
  RUN_TEST(test_boot_sync_survives_millis_wraparound);
  RUN_TEST(test_boot_sync_state_names);
}
