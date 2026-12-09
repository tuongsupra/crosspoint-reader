#include "AutoSyncPolicy.h"

namespace dcna {

AutoSyncStart shouldStart(const AutoSyncInputs& in) {
  if (!in.settingEnabled) return AutoSyncStart::SkipDisabled;
  if (!in.hasCredentials) return AutoSyncStart::SkipNoAccount;
  if (!in.hasSavedWifi) return AutoSyncStart::SkipNoWifi;
  if (in.alreadySyncedThisOpen) return AutoSyncStart::SkipAlreadyDone;
  if (in.batteryPercent >= 0 && in.batteryPercent < AUTO_SYNC_MIN_BATTERY_PERCENT) {
    return AutoSyncStart::SkipLowBattery;
  }
  return AutoSyncStart::Run;
}

AutoSyncAction decide(const ProgressComparison comparison, const bool userMovedSinceOpen) {
  switch (comparison) {
    case ProgressComparison::RemoteAhead:
      return userMovedSinceOpen ? AutoSyncAction::None : AutoSyncAction::JumpToRemote;
    case ProgressComparison::LocalAhead:
      return AutoSyncAction::PushLocal;
    case ProgressComparison::Synchronized:
    case ProgressComparison::Unknown:
      return AutoSyncAction::None;
  }
  return AutoSyncAction::None;
}

uint32_t remainingBudgetMs(const uint32_t startedMs, const uint32_t nowMs, const uint32_t totalBudgetMs) {
  const uint32_t elapsed = nowMs - startedMs;
  if (elapsed >= totalBudgetMs) return 0;
  return totalBudgetMs - elapsed;
}

bool resolveSyncOnSleep(const bool hasSavedKey, const bool savedValue, const bool dcnaBuild) {
  return hasSavedKey ? savedValue : dcnaBuild;
}

uint8_t resolveAutoSyncOpen(const bool hasSavedKey, const uint8_t savedValue) {
  if (!hasSavedKey) return 1;
  return savedValue < 2 ? savedValue : 1;
}

bool isStatusBarCancelTap(const int tapY, const int screenHeight, const int cancelBandPx) {
  if (screenHeight <= 0 || cancelBandPx <= 0) return false;
  if (tapY < 0 || tapY >= screenHeight) return false;
  return tapY >= screenHeight - cancelBandPx;
}

int statusBarCancelBandPx(const int bottomInsetPx, const int statusBarHeightPx) {
  const int safeInset = bottomInsetPx > 0 ? bottomInsetPx : 0;
  const int safeBar = statusBarHeightPx > 0 ? statusBarHeightPx : 0;
  const int padded = safeInset + safeBar + AUTO_SYNC_CANCEL_PADDING_PX;
  return padded > AUTO_SYNC_CANCEL_BAND_PX ? padded : AUTO_SYNC_CANCEL_BAND_PX;
}

bool sleepBatteryAllowsSync(const int batteryPercent) {
  return batteryPercent < 0 || batteryPercent >= SLEEP_SYNC_MIN_BATTERY_PERCENT;
}

const char* stageName(const AutoSyncStage stage) {
  switch (stage) {
    case AutoSyncStage::Idle:
      return "idle";
    case AutoSyncStage::JoiningWifi:
      return "joining_wifi";
    case AutoSyncStage::Pulling:
      return "pulling";
    case AutoSyncStage::Pushing:
      return "pushing";
  }
  return "unknown";
}

const char* startReasonName(const AutoSyncStart reason) {
  switch (reason) {
    case AutoSyncStart::Run:
      return "run";
    case AutoSyncStart::SkipDisabled:
      return "disabled";
    case AutoSyncStart::SkipNoAccount:
      return "no_account";
    case AutoSyncStart::SkipNoWifi:
      return "no_wifi";
    case AutoSyncStart::SkipLowBattery:
      return "low_battery";
    case AutoSyncStart::SkipAlreadyDone:
      return "already_done";
  }
  return "unknown";
}

const char* actionName(const AutoSyncAction action) {
  switch (action) {
    case AutoSyncAction::None:
      return "none";
    case AutoSyncAction::JumpToRemote:
      return "jump_to_remote";
    case AutoSyncAction::PushLocal:
      return "push_local";
  }
  return "unknown";
}

}  // namespace dcna
