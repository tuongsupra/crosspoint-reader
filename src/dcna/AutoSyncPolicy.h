#pragma once

#include <ProgressComparison.h>

#include <cstdint>

namespace dcna {

constexpr int AUTO_SYNC_MIN_BATTERY_PERCENT = 15;
constexpr int SLEEP_SYNC_MIN_BATTERY_PERCENT = 20;
constexpr uint32_t AUTO_SYNC_TOTAL_TIMEOUT_MS = 30000;
constexpr int AUTO_SYNC_CANCEL_BAND_PX = 64;
constexpr int AUTO_SYNC_CANCEL_PADDING_PX = 24;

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

enum class AutoSyncStage : uint8_t {
  Idle,
  JoiningWifi,
  Pulling,
  Pushing,
};

// Priority order: Disabled > NoAccount > NoWifi > AlreadyDone > LowBattery.
// Unknown battery (-1) is allowed to run; known battery < 15% is skipped.
AutoSyncStart shouldStart(const AutoSyncInputs& in);

// Never jumps backward. RemoteAhead only jumps when the user has not turned a
// page since the book opened; LocalAhead always pushes in the background.
AutoSyncAction decide(ProgressComparison comparison, bool userMovedSinceOpen);

// Remaining milliseconds in a bounded budget, handling 32-bit millis() wrap-around.
uint32_t remainingBudgetMs(uint32_t startedMs, uint32_t nowMs, uint32_t totalBudgetMs);

// Resolves Sync on Sleep from saved JSON state: preserves explicit saved value
// (including false) and applies the build default only when the key is absent.
bool resolveSyncOnSleep(bool hasSavedKey, bool savedValue, bool dcnaBuild);

// Resolves dcnaAutoSyncOpen from saved JSON state: defaults to 1 when absent,
// preserves 0/1, clamps out-of-range values to 1.
uint8_t resolveAutoSyncOpen(bool hasSavedKey, uint8_t savedValue);

// True when a tap lands inside the bottom status-bar cancel strip.
bool isStatusBarCancelTap(int tapY, int screenHeight, int cancelBandPx = AUTO_SYNC_CANCEL_BAND_PX);

// Computes bottom touch strip height covering the status bar plus inset padding.
int statusBarCancelBandPx(int bottomInsetPx, int statusBarHeightPx);

// Sleep sync requires >= 20% battery when known; unknown (-1) is allowed.
bool sleepBatteryAllowsSync(int batteryPercent);

const char* startReasonName(AutoSyncStart reason);
const char* actionName(AutoSyncAction action);
const char* stageName(AutoSyncStage stage);

}  // namespace dcna
