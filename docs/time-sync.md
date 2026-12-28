# Time sync — boot policy

The camera treats its wall clock as a **cache** that is refreshed from the best
source available. The PCF8523 RTC is the offline fallback, not the authority
whenever a saved Wi-Fi network is reachable.

## Boot sequence

1. `QuestClock::begin()` restores the last known epoch immediately, in order:
   external RTC (PCF8523) → ESP32 internal RTC across deep sleep → NVS epoch →
   virtual date. The OLED shows today's quest from that date without waiting for
   the radio.
2. `BootTimeSyncPolicy::begin()` runs when at least one Wi-Fi profile is saved.
   `QuestNetworkManager` scans, associates, and starts SNTP.
3. **Only a verified SNTP sync counts.** The boot-restored epoch already makes
   `time(nullptr)` plausible, so `QuestNetworkManager::pollNtp()` waits for the
   SNTP notification callback (`sntp_set_time_sync_notification_cb`), not just a
   plausible system clock.
4. On success, `QuestClock::setEpoch(epoch, TimeSource::Ntp)` replaces the
   restored time (including backwards jumps on the first sync of a boot), writes
   it back to the RTC, and refreshes the quest — the local date may roll over.
5. On no saved network, link failure / AP fallback, or NTP timeout, the restored
   RTC/virtual clock stands.

## State machine

`include/time_sync_policy.h`, `src/time_sync_policy.cpp` — pure and host-tested.

```mermaid
stateDiagram-v2
  [*] --> Disabled: no saved profiles
  [*] --> WaitingLink: saved profiles
  WaitingLink --> WaitingNtp: link online
  WaitingLink --> NoLink: link failed / 30 s deadline
  WaitingNtp --> Synced: verified NTP applied
  WaitingNtp --> NoNtp: NTP timeout / deadline
  Disabled --> [*]
  NoLink --> [*]
  NoNtp --> [*]
  Synced --> [*]
```

- Overall deadline: `kBootSyncDeadlineMs` (30 s) from `begin()`, sized above the
  scan/connect timeouts plus the 8 s NTP timeout.
- `NoLink` / `NoNtp` are terminal for the policy, but a late SNTP reply or a
  browser `POST /api/time` still updates the clock normally.
- A browser sync satisfies the policy (`Synced`) if it lands while waiting.

## Trust order

| Source | `TimeSource` | Role |
|---|---|---|
| NTP over Wi-Fi | `ntp` | Preferred; verified via SNTP callback |
| Browser `POST /api/time` | `browser` | Network-grade correction while a UI is open |
| PCF8523 RTC | `rtc` | Cache of the last good network time; offline fallback |
| NVS / ESP32 internal RTC | `virtual` | Last-resort continuity without an RTC |

`QuestClock` enforces sanity: implausible epochs are rejected, and an
authoritative source may correct backwards once per boot. Every authoritative
write also updates the RTC so the next offline boot starts from corrected time.

## Observability

- Serial log: `TimeSync: boot policy <state> (<source>)` on each transition.
- `TIME` and `STATUS` include `bootsync=<state>` (`disabled`, `waiting-link`,
  `waiting-ntp`, `synced`, `no-link`, `no-ntp`).
- `QuestNetworkManager::ntpState()` exposes `Idle` / `Pending` / `Succeeded` /
  `Failed` to the loop task; `consumePendingEpoch()` still hands off the epoch so
  only the loop task writes NVS.
