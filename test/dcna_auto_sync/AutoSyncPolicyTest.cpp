#include <gtest/gtest.h>

#include <array>
#include <cstdint>

#include "dcna/AutoSyncPolicy.h"

namespace {

dcna::AutoSyncInputs readyInputs() {
  dcna::AutoSyncInputs in;
  in.settingEnabled = true;
  in.hasCredentials = true;
  in.hasSavedWifi = true;
  in.batteryPercent = 80;
  in.alreadySyncedThisOpen = false;
  return in;
}

TEST(AutoSyncPolicy, ShouldStartRunsWhenAllConditionsMet) {
  EXPECT_EQ(dcna::shouldStart(readyInputs()), dcna::AutoSyncStart::Run);
}

TEST(AutoSyncPolicy, ShouldStartSkipsIndividualReasons) {
  {
    auto in = readyInputs();
    in.settingEnabled = false;
    EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::SkipDisabled);
  }
  {
    auto in = readyInputs();
    in.hasCredentials = false;
    EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::SkipNoAccount);
  }
  {
    auto in = readyInputs();
    in.hasSavedWifi = false;
    EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::SkipNoWifi);
  }
  {
    auto in = readyInputs();
    in.alreadySyncedThisOpen = true;
    EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::SkipAlreadyDone);
  }
  {
    auto in = readyInputs();
    in.batteryPercent = 14;
    EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::SkipLowBattery);
  }
}

TEST(AutoSyncPolicy, BatteryThresholdsAndUnknown) {
  auto in = readyInputs();

  in.batteryPercent = 0;
  EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::SkipLowBattery);

  in.batteryPercent = 14;
  EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::SkipLowBattery);

  in.batteryPercent = 15;
  EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::Run);

  in.batteryPercent = 100;
  EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::Run);

  in.batteryPercent = -1;
  EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::Run);
}

TEST(AutoSyncPolicy, PriorityOrderDisabledOverEverything) {
  dcna::AutoSyncInputs in;
  in.settingEnabled = false;
  in.hasCredentials = false;
  in.hasSavedWifi = false;
  in.alreadySyncedThisOpen = true;
  in.batteryPercent = 5;
  EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::SkipDisabled);

  in.settingEnabled = true;
  EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::SkipNoAccount);

  in.hasCredentials = true;
  EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::SkipNoWifi);

  in.hasSavedWifi = true;
  EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::SkipAlreadyDone);

  in.alreadySyncedThisOpen = false;
  EXPECT_EQ(dcna::shouldStart(in), dcna::AutoSyncStart::SkipLowBattery);
}

TEST(AutoSyncPolicy, DecideHandlesAllOutcomes) {
  EXPECT_EQ(dcna::decide(ProgressComparison::RemoteAhead, false), dcna::AutoSyncAction::JumpToRemote);
  EXPECT_EQ(dcna::decide(ProgressComparison::RemoteAhead, true), dcna::AutoSyncAction::None);

  EXPECT_EQ(dcna::decide(ProgressComparison::LocalAhead, false), dcna::AutoSyncAction::PushLocal);
  EXPECT_EQ(dcna::decide(ProgressComparison::LocalAhead, true), dcna::AutoSyncAction::PushLocal);

  EXPECT_EQ(dcna::decide(ProgressComparison::Synchronized, false), dcna::AutoSyncAction::None);
  EXPECT_EQ(dcna::decide(ProgressComparison::Synchronized, true), dcna::AutoSyncAction::None);

  EXPECT_EQ(dcna::decide(ProgressComparison::Unknown, false), dcna::AutoSyncAction::None);
  EXPECT_EQ(dcna::decide(ProgressComparison::Unknown, true), dcna::AutoSyncAction::None);
}

TEST(AutoSyncPolicy, NeverJumpsUnlessRemoteIsStrictlyAheadAndUserDidNotMove) {
  constexpr std::array<ProgressComparison, 4> kAllComparisons = {
      ProgressComparison::LocalAhead,
      ProgressComparison::Synchronized,
      ProgressComparison::RemoteAhead,
      ProgressComparison::Unknown,
  };
  for (const auto cmp : kAllComparisons) {
    for (const bool userMoved : {false, true}) {
      const auto action = dcna::decide(cmp, userMoved);
      if (action == dcna::AutoSyncAction::JumpToRemote) {
        EXPECT_EQ(cmp, ProgressComparison::RemoteAhead);
        EXPECT_FALSE(userMoved);
      }
      if (cmp != ProgressComparison::RemoteAhead) {
        EXPECT_NE(action, dcna::AutoSyncAction::JumpToRemote);
      }
    }
  }
}

TEST(AutoSyncPolicy, RemainingBudgetHandlesNormalExpiredAndWrapAround) {
  EXPECT_EQ(dcna::remainingBudgetMs(1000, 1000, 10000), 10000u);
  EXPECT_EQ(dcna::remainingBudgetMs(1000, 4500, 10000), 6500u);
  EXPECT_EQ(dcna::remainingBudgetMs(1000, 11000, 10000), 0u);
  EXPECT_EQ(dcna::remainingBudgetMs(1000, 25000, 10000), 0u);
  EXPECT_EQ(dcna::remainingBudgetMs(0xFFFFFF00u, 0x00000100u, 10000u), 9488u);
  EXPECT_EQ(dcna::remainingBudgetMs(0xFFFFFF00u, 0x00003000u, 10000u), 0u);
}

TEST(AutoSyncPolicy, SyncOnSleepDefaultAndMigrationPreservesExplicitFalse) {
  EXPECT_TRUE(dcna::resolveSyncOnSleep(/*hasSavedKey=*/false, false, /*dcnaBuild=*/true));
  EXPECT_FALSE(dcna::resolveSyncOnSleep(/*hasSavedKey=*/false, false, /*dcnaBuild=*/false));
  EXPECT_FALSE(dcna::resolveSyncOnSleep(/*hasSavedKey=*/true, false, /*dcnaBuild=*/true));
  EXPECT_TRUE(dcna::resolveSyncOnSleep(/*hasSavedKey=*/true, true, /*dcnaBuild=*/false));
}

TEST(AutoSyncPolicy, AutoSyncOpenDefaultAndClamping) {
  EXPECT_EQ(dcna::resolveAutoSyncOpen(/*hasSavedKey=*/false, 0), 1u);
  EXPECT_EQ(dcna::resolveAutoSyncOpen(/*hasSavedKey=*/true, 0), 0u);
  EXPECT_EQ(dcna::resolveAutoSyncOpen(/*hasSavedKey=*/true, 1), 1u);
  EXPECT_EQ(dcna::resolveAutoSyncOpen(/*hasSavedKey=*/true, 7), 1u);
}

TEST(AutoSyncPolicy, TimeoutIsThirtySeconds) { EXPECT_EQ(dcna::AUTO_SYNC_TOTAL_TIMEOUT_MS, 30000u); }

TEST(AutoSyncPolicy, StatusBarCancelTapMatchesBottomStripOnly) {
  EXPECT_FALSE(dcna::isStatusBarCancelTap(0, 1216, 64));
  EXPECT_FALSE(dcna::isStatusBarCancelTap(1151, 1216, 64));
  EXPECT_TRUE(dcna::isStatusBarCancelTap(1152, 1216, 64));
  EXPECT_TRUE(dcna::isStatusBarCancelTap(1215, 1216, 64));
  EXPECT_FALSE(dcna::isStatusBarCancelTap(1216, 1216, 64));
  EXPECT_FALSE(dcna::isStatusBarCancelTap(-1, 1216, 64));
  EXPECT_FALSE(dcna::isStatusBarCancelTap(100, 0, 64));
}

TEST(AutoSyncPolicy, SleepBatteryThresholdAllowsAtOrAboveTwentyOrUnknown) {
  EXPECT_FALSE(dcna::sleepBatteryAllowsSync(0));
  EXPECT_FALSE(dcna::sleepBatteryAllowsSync(19));
  EXPECT_TRUE(dcna::sleepBatteryAllowsSync(20));
  EXPECT_TRUE(dcna::sleepBatteryAllowsSync(100));
  EXPECT_TRUE(dcna::sleepBatteryAllowsSync(-1));
}

TEST(AutoSyncPolicy, CancelBandHeightRespectsMinimumAndInsets) {
  EXPECT_EQ(dcna::statusBarCancelBandPx(0, 20), 64);
  EXPECT_EQ(dcna::statusBarCancelBandPx(10, 30), 64);
  EXPECT_EQ(dcna::statusBarCancelBandPx(40, 32), 96);
  EXPECT_EQ(dcna::statusBarCancelBandPx(-10, -5), 64);
}

}  // namespace
