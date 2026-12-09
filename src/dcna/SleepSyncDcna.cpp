#if CUSTOM_DCNA_FEATURES

#include "SleepSyncDcna.h"

#include <Arduino.h>
#include <GfxRenderer.h>
#include <HalGPIO.h>
#include <HalMemory.h>
#include <HalPowerManager.h>
#include <I18n.h>
#include <KOReaderCredentialStore.h>
#include <Logging.h>
#include <WiFi.h>

#include <algorithm>
#include <atomic>
#include <cstring>

#include "AutoSyncPolicy.h"
#include "SavedWifiJoin.h"
#include "WifiCredentialStore.h"
#include "activities/RenderLock.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "network/WifiPowerSaveGuard.h"
#include "sync/SyncEngine.h"

namespace dcna {
namespace {

constexpr uint32_t SLEEP_CANCEL_GRACE_MS = 300;
constexpr uint32_t SLEEP_WIFI_BUDGET_MS = 12000;
constexpr uint32_t SLEEP_HTTP_TIMEOUT_CAP_MS = 15000;
constexpr uint16_t SLEEP_MIN_BATTERY_PERCENT = 20;

struct SleepCancelState {
  HalGPIO* gpio = nullptr;
  uint32_t startedMs = 0;
  uint32_t totalBudgetMs = AUTO_SYNC_TOTAL_TIMEOUT_MS;
  std::atomic<bool> cancelled{false};
  bool seenRelease = false;
  // Saved background behind the status box so updating the status line redraws cleanly.
  GfxRenderer* renderer = nullptr;
  HalMemory::PsramBuffer savedFrame;
  size_t savedFrameSize = 0;
  bool hasSavedFrame = false;

  void pollInput() {
    if (cancelled.load(std::memory_order_acquire) || !gpio) return;
    const bool active = gpio->rawInputActive();
    if (!active) {
      seenRelease = true;
      return;
    }
    const uint32_t elapsed = static_cast<uint32_t>(millis()) - startedMs;
    if (seenRelease && elapsed >= SLEEP_CANCEL_GRACE_MS) {
      cancelled.store(true, std::memory_order_release);
      LOG_INF("SLP", "Sleep sync cancelled by user input");
    }
  }

  bool shouldAbort() {
    pollInput();
    return cancelled.load(std::memory_order_acquire) ||
           remainingBudgetMs(startedMs, static_cast<uint32_t>(millis()), totalBudgetMs) == 0;
  }
};

void pollSleepCancel(void* ctx) { static_cast<SleepCancelState*>(ctx)->pollInput(); }

bool shouldAbortSleepRequest(void* ctx) { return static_cast<SleepCancelState*>(ctx)->shouldAbort(); }

// Draws a centered two-line status box (status + cancel hint) using the active theme's popup metrics.
void drawSleepStatusBox(GfxRenderer& renderer, const char* statusText, const char* hintText) {
  RenderLock lock;
  const auto& metrics = UITheme::getInstance().getMetrics();
  const int marginX = metrics.popupMarginX;
  const int marginY = metrics.popupMarginY;
  const int frameThickness = metrics.popupFrameThickness;
  const EpdFontFamily::Style titleStyle = metrics.popupTextBold ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR;

  const int maxW = std::max(120, renderer.getScreenWidth() - 48);
  const std::string statusStr = renderer.truncatedText(UI_12_FONT_ID, statusText, maxW - marginX * 2, titleStyle);
  const std::string hintStr = renderer.truncatedText(UI_10_FONT_ID, hintText, maxW - marginX * 2);

  const int statusW = renderer.getTextWidth(UI_12_FONT_ID, statusStr.c_str(), titleStyle);
  const int hintW = renderer.getTextWidth(UI_10_FONT_ID, hintStr.c_str());
  const int statusH = renderer.getLineHeight(UI_12_FONT_ID);
  const int hintH = renderer.getLineHeight(UI_10_FONT_ID);
  const int lineGap = 10;

  const int contentW = std::max(statusW, hintW);
  const int w = std::min(maxW, contentW + marginX * 2);
  const int h = statusH + lineGap + hintH + marginY * 2;
  const int x = (renderer.getScreenWidth() - w) / 2;
  const int y = static_cast<int>(renderer.getScreenHeight() * metrics.popupTopOffsetRatio);

  const bool useRounded = metrics.popupCornerRadius > 0;
  if (useRounded) {
    renderer.fillRoundedRect(x - frameThickness, y - frameThickness, w + frameThickness * 2, h + frameThickness * 2,
                             metrics.popupCornerRadius + frameThickness, Color::White);
    renderer.fillRoundedRect(x, y, w, h, metrics.popupCornerRadius, Color::Black);
  } else {
    renderer.fillRect(x - frameThickness, y - frameThickness, w + frameThickness * 2, h + frameThickness * 2, true);
    renderer.fillRect(x, y, w, h, false);
  }

  const int statusX = x + (w - statusW) / 2;
  const int statusY = y + marginY + metrics.popupTextBaselineOffsetY;
  renderer.drawText(UI_12_FONT_ID, statusX, statusY, statusStr.c_str(), metrics.popupTextInverted, titleStyle);

  const int hintX = x + (w - hintW) / 2;
  const int hintY = statusY + statusH + lineGap;
  renderer.drawText(UI_10_FONT_ID, hintX, hintY, hintStr.c_str(), metrics.popupTextInverted);

  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}

void onSleepSyncPushing(void* ctx) {
  auto* state = static_cast<SleepCancelState*>(ctx);
  if (!state || !state->renderer || state->cancelled.load(std::memory_order_acquire)) return;
  drawSleepStatusBox(*state->renderer, tr(STR_DCNA_SYNC_PUSHING), tr(STR_DCNA_SYNC_CANCEL_HINT));
}

bool batteryAllowsSleepWifi() {
  uint16_t battery = 0;
  if (!powerManager.readBatteryPercentage(battery)) {
    LOG_INF("SLP", "Battery level unreadable; joining Wi-Fi anyway");
    return true;
  }
  if (battery < SLEEP_MIN_BATTERY_PERCENT) {
    LOG_INF("SLP", "Sleep Wi-Fi join skipped: battery %u%% is below %u%%", battery, SLEEP_MIN_BATTERY_PERCENT);
    return false;
  }
  return true;
}

}  // namespace

bool joinWifiForSleepDcna(GfxRenderer& renderer, HalGPIO& gpio, const bool showPopup) {
  if (WiFi.status() == WL_CONNECTED) return true;
  if (!batteryAllowsSleepWifi()) return false;

  if (WIFI_STORE.getCredentialCount() == 0) {
    WIFI_STORE.loadFromFile();
  }
  if (WIFI_STORE.getCredentialCount() == 0) {
    LOG_INF("SLP", "Sleep Wi-Fi join skipped: no saved network");
    return false;
  }

  SleepCancelState cancel;
  cancel.gpio = &gpio;
  cancel.startedMs = static_cast<uint32_t>(millis());
  cancel.totalBudgetMs = SLEEP_WIFI_BUDGET_MS;
  cancel.seenRelease = !gpio.rawInputActive();

  if (showPopup) {
    drawSleepStatusBox(renderer, tr(STR_DCNA_SYNC_JOINING_WIFI), tr(STR_DCNA_SYNC_CANCEL_HINT));
  }

  const bool connected =
      joinSavedWifi(cancel.startedMs, SLEEP_WIFI_BUDGET_MS, cancel.cancelled, &pollSleepCancel, &cancel);
  if (!connected) {
    stopWifiCleanly();
    return false;
  }
  return true;
}

void runSleepSyncWithStatus(GfxRenderer& renderer, HalGPIO& gpio, const bool allowNetwork,
                            const bool preserveFramebuffer) {
  if (!syncEngine::sleepSyncPending()) return;
  if (!allowNetwork) {
    LOG_INF("SLP", "Sync on sleep skipped: network not allowed");
    return;
  }
  if (!batteryAllowsSleepWifi()) return;

  if (WIFI_STORE.getCredentialCount() == 0) {
    WIFI_STORE.loadFromFile();
  }
  if (WIFI_STORE.getCredentialCount() == 0) {
    LOG_INF("SLP", "Sync on sleep skipped: no saved Wi-Fi network");
    return;
  }

  SleepCancelState state;
  state.gpio = &gpio;
  state.renderer = &renderer;
  state.startedMs = static_cast<uint32_t>(millis());
  state.totalBudgetMs = AUTO_SYNC_TOTAL_TIMEOUT_MS;
  state.seenRelease = !gpio.rawInputActive();

  // Preserve the clean page framebuffer when Quick Resume sleep mode is active
  // so the status box never lingers on the saved Quick Resume sleep image.
  if (preserveFramebuffer) {
    const size_t fbSize = renderer.getBufferSize();
    state.savedFrame = HalMemory::allocatePsram(fbSize);
    if (state.savedFrame) {
      RenderLock lock;
      memcpy(state.savedFrame.get(), renderer.getFrameBuffer(), fbSize);
      state.savedFrameSize = fbSize;
      state.hasSavedFrame = true;
    }
  }

  drawSleepStatusBox(renderer, tr(STR_DCNA_SYNC_JOINING_WIFI), tr(STR_DCNA_SYNC_CANCEL_HINT));

  if (!syncEngine::prepareSleepSync()) {
    LOG_INF("SLP", "Sync on sleep: prepareSleepSync returned false");
  } else {
    const bool connected =
        joinSavedWifi(state.startedMs, AUTO_SYNC_TOTAL_TIMEOUT_MS, state.cancelled, &pollSleepCancel, &state);
    if (connected && !state.shouldAbort()) {
      drawSleepStatusBox(renderer, tr(STR_DCNA_SYNC_PULLING), tr(STR_DCNA_SYNC_CANCEL_HINT));
      {
        WifiPowerSaveGuard psGuard;
        const uint32_t rem =
            remainingBudgetMs(state.startedMs, static_cast<uint32_t>(millis()), AUTO_SYNC_TOTAL_TIMEOUT_MS);
        const uint32_t reqTimeout = std::min<uint32_t>(rem > 0 ? rem : 1u, SLEEP_HTTP_TIMEOUT_CAP_MS);
        const KOReaderSyncClient::RequestBudget budget{reqTimeout, &shouldAbortSleepRequest, &state};
        syncEngine::syncOnSleepBudgeted(budget, KOREADER_STORE.getSyncClippings(), &onSleepSyncPushing, &state);
      }
    }
  }

  stopWifiCleanly();
  const uint32_t elapsed = static_cast<uint32_t>(millis()) - state.startedMs;
  LOG_INF("SLP", "Sync on sleep finished in %lu ms (cancelled=%d)", static_cast<unsigned long>(elapsed),
          state.cancelled.load(std::memory_order_acquire) ? 1 : 0);

  if (state.hasSavedFrame) {
    RenderLock lock;
    memcpy(renderer.getFrameBuffer(), state.savedFrame.get(), state.savedFrameSize);
  }
}

}  // namespace dcna

#endif
