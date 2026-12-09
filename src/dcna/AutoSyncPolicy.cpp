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
