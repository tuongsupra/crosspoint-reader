#pragma once

#include <ProgressComparison.h>

#include <cstdint>

namespace dcna {

constexpr int AUTO_SYNC_MIN_BATTERY_PERCENT = 15;
constexpr uint32_t AUTO_SYNC_TOTAL_TIMEOUT_MS = 10000;

struct AutoSyncInputs {
  bool settingEnabled = false;
  bool hasCredentials = false;
  bool hasSavedWifi = false;
  int batteryPercent = -1;  // -1 = unknown / unreadable
  bool alreadySyncedThisOpen = false;
};

enum class AutoSyncStart : uint8_t {
  Run,
  SkipDisabled,
  SkipNoAccount,
  SkipNoWifi,
  SkipLowBattery,
  SkipAlreadyDone,
};

enum class AutoSyncAction : uint8_t {
  None,
  JumpToRemote,
  PushLocal,
};

// Priority order: Disabled > NoAccount > NoWifi > AlreadyDone > LowBattery.
// Unknown battery (-1) is allowed to run; known battery < 15% is skipped.
AutoSyncStart shouldStart(const AutoSyncInputs& in);

// Never jumps backward. RemoteAhead only jumps when the user has not turned a
// page since the book opened; LocalAhead always pushes in the background.
AutoSyncAction decide(ProgressComparison comparison, bool userMovedSinceOpen);

// Remaining milliseconds in a bounded budget, handling 32-bit millis() wrap-around.
uint32_t remainingBudgetMs(uint32_t startedMs, uint32_t nowMs, uint32_t totalBudgetMs);

const char* startReasonName(AutoSyncStart reason);
const char* actionName(AutoSyncAction action);

}  // namespace dcna
