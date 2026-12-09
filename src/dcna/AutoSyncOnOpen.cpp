#if CUSTOM_DCNA_FEATURES

#include "AutoSyncOnOpen.h"

#include <Arduino.h>
#include <Epub.h>
#include <GfxRenderer.h>
#include <HalMemory.h>
#include <HalPowerManager.h>
#include <I18n.h>
#include <KOReaderCredentialStore.h>
#include <Logging.h>
#include <ProgressComparison.h>
#include <ProgressMapper.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include <algorithm>
#include <new>
#include <utility>

#include "AutoSyncPolicy.h"
#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "SavedWifiJoin.h"
#include "WifiCredentialStore.h"
#include "activities/ActivityResult.h"
#include "activities/RenderLock.h"
#include "components/UITheme.h"
#include "network/WifiPowerSaveGuard.h"
#include "sync/SyncEngine.h"

namespace dcna {
namespace {

// 12 KB internal stack: measured peak usage on M4P during TLSv1.3 was 4,612 B
// (stack_hwm=7,676 B). Logged via uxTaskGetStackHighWaterMark() on every run.
constexpr uint32_t WORKER_STACK_BYTES = 12288;
constexpr uint32_t TOAST_DURATION_MS = 3000;
constexpr uint32_t CMD_WAIT_CAP_MS = 2000;
constexpr uint32_t HTTP_REQUEST_TIMEOUT_CAP_MS = 15000;

enum class JobState : uint8_t {
  Idle,
  RunningPull,
  PullReady,
  RunningPush,
  Finishing,
  Finished,
};

enum class WorkerCommand : uint8_t {
  Finish,
  Push,
};

std::atomic<bool> gWorkerActive{false};
// Accessed only on the main loop task (setup/goHome/loadBook/launchKOReaderSync).
std::string gSuppressedPath;
bool gWifiStoreLoadedOnce = false;

void logHeap(const char* stage) {
  const auto internal = HalMemory::getInternalHeap();
#ifdef BOARD_HAS_PSRAM
  const auto psram = HalMemory::getPsramHeap();
  LOG_INF("AUTOSYNC", "Heap [%s]: internal free=%zu largest=%zu | psram free=%zu largest=%zu", stage,
          internal.freeBytes, internal.largestBlockBytes, psram.freeBytes, psram.largestBlockBytes);
#else
  LOG_INF("AUTOSYNC", "Heap [%s]: internal free=%zu largest=%zu", stage, internal.freeBytes,
          internal.largestBlockBytes);
#endif
}

const char* stageLabel(const AutoSyncStage stage) {
  switch (stage) {
    case AutoSyncStage::JoiningWifi:
      return tr(STR_DCNA_SYNC_JOINING_WIFI);
    case AutoSyncStage::Pulling:
      return tr(STR_DCNA_SYNC_PULLING);
    case AutoSyncStage::Pushing:
      return tr(STR_UPLOAD_PROGRESS);
    case AutoSyncStage::Idle:
      return nullptr;
  }
  return nullptr;
}

CrossPointPosition mapRemoteProgress(const std::shared_ptr<Epub>& epub, GfxRenderer& renderer,
                                     const KOReaderProgress& progress, const CrossPointPosition& localPosition) {
  const SavedProgressPosition koPos = {progress.progress, progress.percentage};
  CrossPointPosition mapped =
      ProgressMapper::toCrossPoint(epub, koPos, renderer, localPosition.spineIndex, localPosition.totalPages);
  if (!mapped.hasVisibleTextOffset && progress.position.has_value()) {
    const bool sameXPath = progress.position->xpath == progress.progress;
    if (const auto richMapped = ProgressMapper::fromRichPosition(epub, *progress.position, renderer, sameXPath)) {
      mapped = *richMapped;
    }
  }
  return mapped;
}

}  // namespace

struct AutoSyncJob {
  std::string bookPath;
  uint32_t startedMs = 0;
  std::atomic<bool> cancelRequested{false};
  // Set if cancelAndWait() had to detach before the worker exited, so a late
  // unwinding worker never tears down Wi-Fi owned by a subsequent activity/sleep.
  std::atomic<bool> skipWifiTeardown{false};
  std::atomic<bool> pullReady{false};
  std::atomic<AutoSyncStage> stage{AutoSyncStage::JoiningWifi};
  std::atomic<JobState> state{JobState::Idle};
  std::atomic<WorkerCommand> command{WorkerCommand::Finish};
  syncEngine::Pull pullResult;
  KOReaderProgress uploadPayload;
  SemaphoreHandle_t cmdSem = nullptr;
  SemaphoreHandle_t doneSem = nullptr;

  AutoSyncJob() : cmdSem(xSemaphoreCreateBinary()), doneSem(xSemaphoreCreateBinary()) {}
  ~AutoSyncJob() {
    if (cmdSem) vSemaphoreDelete(cmdSem);
    if (doneSem) vSemaphoreDelete(doneSem);
  }
  AutoSyncJob(const AutoSyncJob&) = delete;
  AutoSyncJob& operator=(const AutoSyncJob&) = delete;
};

namespace {

bool shouldAbortRequest(void* ctx) {
  const auto* job = static_cast<const AutoSyncJob*>(ctx);
  return job->cancelRequested.load(std::memory_order_acquire) ||
         remainingBudgetMs(job->startedMs, static_cast<uint32_t>(millis()), AUTO_SYNC_TOTAL_TIMEOUT_MS) == 0;
}

KOReaderSyncClient::RequestBudget makeBudget(AutoSyncJob& job) {
  const uint32_t rem = remainingBudgetMs(job.startedMs, static_cast<uint32_t>(millis()), AUTO_SYNC_TOTAL_TIMEOUT_MS);
  const uint32_t capped = std::min<uint32_t>(rem, HTTP_REQUEST_TIMEOUT_CAP_MS);
  return KOReaderSyncClient::RequestBudget{capped > 0 ? capped : 1u, &shouldAbortRequest, &job};
}

void teardownWifiIfOwned(const AutoSyncJob& job) {
  if (job.skipWifiTeardown.load(std::memory_order_acquire)) {
    LOG_INF("AUTOSYNC", "Skipping Wi-Fi teardown after detach");
    return;
  }
  stopWifiCleanly();
  logHeap("after_wifi_off");
}

void runWorker(AutoSyncJob& job) {
  logHeap("before_wifi");
  job.stage.store(AutoSyncStage::JoiningWifi, std::memory_order_release);

  const bool wifiConnected = joinSavedWifi(job.startedMs, AUTO_SYNC_TOTAL_TIMEOUT_MS, job.cancelRequested);
  if (!wifiConnected) {
    LOG_INF("AUTOSYNC", "Skipped network exchange: Wi-Fi unavailable or cancelled");
    teardownWifiIfOwned(job);
    return;
  }

  {
    // Destroyed before teardownWifiIfOwned() below; esp_wifi_set_ps fails on a stopped radio.
    WifiPowerSaveGuard psGuard;
    job.stage.store(AutoSyncStage::Pulling, std::memory_order_release);
    logHeap("before_tls");

    if (!shouldAbortRequest(&job)) {
      job.pullResult = syncEngine::pullProgressOnly(job.bookPath, /*smartSync=*/true, makeBudget(job));
      logHeap("after_tls");

      const bool pullUsable =
          !job.pullResult.documentHash.empty() &&
          (job.pullResult.result == KOReaderSyncClient::OK || job.pullResult.result == KOReaderSyncClient::NOT_FOUND);
      if (!pullUsable) {
        LOG_INF("AUTOSYNC", "Pull ended without actionable result (err=%d http=%d)",
                static_cast<int>(job.pullResult.result), KOReaderSyncClient::lastHttpCode);
      } else if (!job.cancelRequested.load(std::memory_order_acquire)) {
        job.pullReady.store(true, std::memory_order_release);
        job.state.store(JobState::PullReady, std::memory_order_release);
        const uint32_t rem =
            remainingBudgetMs(job.startedMs, static_cast<uint32_t>(millis()), AUTO_SYNC_TOTAL_TIMEOUT_MS);
        const uint32_t waitMs = std::min<uint32_t>(rem, CMD_WAIT_CAP_MS);
        if (waitMs > 0 && xSemaphoreTake(job.cmdSem, pdMS_TO_TICKS(waitMs)) == pdTRUE) {
          if (job.command.load(std::memory_order_acquire) == WorkerCommand::Push && !shouldAbortRequest(&job)) {
            job.stage.store(AutoSyncStage::Pushing, std::memory_order_release);
            const KOReaderSyncClient::Error pushErr = syncEngine::push(job.uploadPayload, makeBudget(job));
            LOG_INF("AUTOSYNC", "Background push result=%d http=%d", static_cast<int>(pushErr),
                    KOReaderSyncClient::lastHttpCode);
          }
        }
      }
    }
  }

  teardownWifiIfOwned(job);
}

void workerTaskEntry(void* param) {
  {
    std::shared_ptr<AutoSyncJob> job;
    {
      std::unique_ptr<std::shared_ptr<AutoSyncJob>> holder(static_cast<std::shared_ptr<AutoSyncJob>*>(param));
      job = std::move(*holder);
    }

    runWorker(*job);

    const uint32_t elapsedMs = static_cast<uint32_t>(millis()) - job->startedMs;
    const size_t stackHwmBytes = static_cast<size_t>(uxTaskGetStackHighWaterMark(nullptr)) * sizeof(StackType_t);
    LOG_INF("AUTOSYNC", "Worker finished in %lu ms (stack_hwm=%zu B)", static_cast<unsigned long>(elapsedMs),
            stackHwmBytes);

    job->stage.store(AutoSyncStage::Idle, std::memory_order_release);
    job->state.store(JobState::Finished, std::memory_order_release);
    gWorkerActive.store(false, std::memory_order_release);
    xSemaphoreGive(job->doneSem);
  }
  vTaskDelete(nullptr);
}

}  // namespace

AutoSyncOnOpen::~AutoSyncOnOpen() { cancelAndWait(2000); }

void AutoSyncOnOpen::suppressNextOpen(const std::string& path) { gSuppressedPath = path; }

void AutoSyncOnOpen::clearSuppression() { gSuppressedPath.clear(); }

bool AutoSyncOnOpen::isWorkerActive() { return gWorkerActive.load(std::memory_order_acquire); }

void AutoSyncOnOpen::prepare(const std::string& path) {
  bookPath = path;
  openStartMs = static_cast<uint32_t>(millis());
  firstPaintLogged = false;
  armed = false;
  userMovedSinceOpen = false;
  resultApplied = false;
  pullConsumed = false;
  displayStage.store(AutoSyncStage::Idle, std::memory_order_release);
  indicatorDrawn.store(false, std::memory_order_release);
  toastActive.store(false, std::memory_order_release);
  toastTimerStarted.store(false, std::memory_order_release);

  const bool suppressed = !gSuppressedPath.empty() && gSuppressedPath == path;
  gSuppressedPath.clear();

  const bool settingEnabled = SETTINGS.dcnaAutoSyncOpen != 0;
  const bool hasCredentials = KOREADER_STORE.hasCredentials();
  const bool alreadyDone = attempted || suppressed;
  attempted = true;

  // Fast-path skip before any SD or battery I/O when disabled, unconfigured, or already done.
  if (!settingEnabled || !hasCredentials || alreadyDone) {
    AutoSyncInputs fast;
    fast.settingEnabled = settingEnabled;
    fast.hasCredentials = hasCredentials;
    fast.hasSavedWifi = true;
    fast.alreadySyncedThisOpen = alreadyDone;
    LOG_INF("AUTOSYNC", "Skip on open: reason=%s", startReasonName(shouldStart(fast)));
    return;
  }

  if (gWorkerActive.load(std::memory_order_acquire)) {
    LOG_INF("AUTOSYNC", "Skip on open: previous sync worker still unwinding");
    return;
  }

  if (!gWifiStoreLoadedOnce && WIFI_STORE.getCredentialCount() == 0) {
    WIFI_STORE.loadFromFile();
    gWifiStoreLoadedOnce = true;
  }
  const bool hasSavedWifi = WIFI_STORE.getCredentialCount() > 0;

  int batteryPercent = -1;
  if (hasSavedWifi) {
    uint16_t rawBattery = 0;
    if (powerManager.readBatteryPercentage(rawBattery)) {
      batteryPercent = static_cast<int>(rawBattery);
    }
  }

  AutoSyncInputs inputs;
  inputs.settingEnabled = settingEnabled;
  inputs.hasCredentials = hasCredentials;
  inputs.hasSavedWifi = hasSavedWifi;
  inputs.batteryPercent = batteryPercent;
  inputs.alreadySyncedThisOpen = false;

  const AutoSyncStart decision = shouldStart(inputs);
  if (decision != AutoSyncStart::Run) {
    LOG_INF("AUTOSYNC", "Skip on open: reason=%s battery=%d", startReasonName(decision), batteryPercent);
    return;
  }

  armed = true;
  displayStage.store(AutoSyncStage::JoiningWifi, std::memory_order_release);
  LOG_INF("AUTOSYNC", "Armed background sync (battery=%d%%)", batteryPercent);
}

void AutoSyncOnOpen::onPageRendered(GfxRenderer& renderer) {
  if (!firstPaintLogged) {
    firstPaintLogged = true;
    const uint32_t elapsed = static_cast<uint32_t>(millis()) - openStartMs;
    LOG_INF("AUTOSYNC", "Open to first paint: %lu ms (setting=%u armed=%u)", static_cast<unsigned long>(elapsed),
            static_cast<unsigned>(SETTINGS.dcnaAutoSyncOpen), armed ? 1u : 0u);
  }
  if (toastActive.load(std::memory_order_acquire)) {
    if (!toastTimerStarted.exchange(true, std::memory_order_acq_rel)) {
      toastStartMs.store(static_cast<uint32_t>(millis()), std::memory_order_release);
    }
    GUI.drawPopup(renderer, tr(STR_DCNA_SYNCED_FROM_SERVER));
  }
}

void AutoSyncOnOpen::decorateStatusTitle(std::string& title, const bool textLaneVisible) const {
  if (!textLaneVisible) return;
  const char* label = stageLabel(displayStage.load(std::memory_order_acquire));
  if (!label) return;
  indicatorDrawn.store(true, std::memory_order_release);
  // Put "[Hủy]" first so narrow status bars never clip the cancel cue off the right edge.
  title = std::string("[") + tr(STR_CANCEL) + "] " + label;
}

bool AutoSyncOnOpen::handleCancelInput(const GfxRenderer& renderer, const MappedInputManager& input) {
  if (displayStage.load(std::memory_order_acquire) == AutoSyncStage::Idle) return false;
  if (!indicatorDrawn.load(std::memory_order_acquire)) return false;
  if (!input.hasTouch()) return false;

  int tx = 0;
  int ty = 0;
  if (!input.wasScreenTapped(tx, ty)) return false;
  int marginTop = 0;
  int marginRight = 0;
  int marginBottom = 0;
  int marginLeft = 0;
  renderer.getOrientedViewableTRBL(&marginTop, &marginRight, &marginBottom, &marginLeft);
  const int cancelBandPx = statusBarCancelBandPx(marginBottom, UITheme::getReaderStatusBarHeight());
  if (!isStatusBarCancelTap(ty, renderer.getScreenHeight(), cancelBandPx)) return false;

  LOG_INF("AUTOSYNC", "Cancelled by user tap on status bar");
  armed = false;
  pullConsumed = true;
  displayStage.store(AutoSyncStage::Idle, std::memory_order_release);
  indicatorDrawn.store(false, std::memory_order_release);
  toastActive.store(false, std::memory_order_release);
  toastTimerStarted.store(false, std::memory_order_release);
  if (job) {
    job->cancelRequested.store(true, std::memory_order_release);
    xSemaphoreGive(job->cmdSem);
  }
  return true;
}

void AutoSyncOnOpen::startWorker(const int spineIndex, const int pageNumber) {
  armed = false;
  initialSpineIndex = spineIndex;
  initialPageNumber = pageNumber;

  if (gWorkerActive.exchange(true, std::memory_order_acq_rel)) {
    LOG_INF("AUTOSYNC", "Previous sync worker still winding down; skipping");
    displayStage.store(AutoSyncStage::Idle, std::memory_order_release);
    return;
  }

  // Checked heap allocation: shared ownership guarantees the worker never
  // dereferences freed memory even if onExit() times out waiting on an SDK call.
  std::shared_ptr<AutoSyncJob> newJob(new (std::nothrow) AutoSyncJob());
  if (!newJob || !newJob->cmdSem || !newJob->doneSem) {
    LOG_ERR("AUTOSYNC", "OOM allocating sync job");
    gWorkerActive.store(false, std::memory_order_release);
    displayStage.store(AutoSyncStage::Idle, std::memory_order_release);
    return;
  }

  newJob->bookPath = bookPath;
  newJob->startedMs = static_cast<uint32_t>(millis());
  newJob->stage.store(AutoSyncStage::JoiningWifi, std::memory_order_release);
  newJob->state.store(JobState::RunningPull, std::memory_order_release);

  auto* taskArg = new (std::nothrow) std::shared_ptr<AutoSyncJob>(newJob);
  if (!taskArg) {
    LOG_ERR("AUTOSYNC", "OOM allocating sync task arg");
    gWorkerActive.store(false, std::memory_order_release);
    displayStage.store(AutoSyncStage::Idle, std::memory_order_release);
    return;
  }

  TaskHandle_t handle = nullptr;
  // Priority 1 on Core 0 matches loopTask without contending with Core 1 rendering,
  // avoiding starvation during partial chapter builds that skip loop delays.
  const BaseType_t created = xTaskCreatePinnedToCore(&workerTaskEntry, "DcnaAutoSync", WORKER_STACK_BYTES, taskArg,
                                                     tskIDLE_PRIORITY + 1, &handle, 0);
  if (created != pdPASS) {
    LOG_ERR("AUTOSYNC", "Failed to create DcnaAutoSync task");
    delete taskArg;
    gWorkerActive.store(false, std::memory_order_release);
    displayStage.store(AutoSyncStage::Idle, std::memory_order_release);
    return;
  }

  job = std::move(newJob);
  LOG_INF("AUTOSYNC", "Started background sync worker");
}

bool AutoSyncOnOpen::tick(const std::shared_ptr<Epub>& epub, GfxRenderer& renderer, const bool overlayOpen,
                          const PositionCallback getPosition, const JumpCallback applyJump, void* ctx) {
  bool needsRepaint = false;

  if (toastActive.load(std::memory_order_acquire) && toastTimerStarted.load(std::memory_order_acquire) &&
      (static_cast<uint32_t>(millis()) - toastStartMs.load(std::memory_order_acquire)) >= TOAST_DURATION_MS) {
    toastActive.store(false, std::memory_order_release);
    toastTimerStarted.store(false, std::memory_order_release);
    needsRepaint = true;
  }

  if (armed) {
    RenderLock lock(RenderLock::Mode::Try);
    if (!lock.ownsLock()) return needsRepaint;
    const CrossPointPosition startPos = getPosition ? getPosition(ctx) : CrossPointPosition{};
    lock.unlock();
    startWorker(startPos.spineIndex, startPos.pageNumber);
    if (!job && !overlayOpen && indicatorDrawn.exchange(false, std::memory_order_acq_rel)) {
      needsRepaint = true;
    }
    return needsRepaint;
  }

  if (!job) {
    if (!overlayOpen && indicatorDrawn.exchange(false, std::memory_order_acq_rel) && !resultApplied) {
      needsRepaint = true;
    }
    return needsRepaint;
  }

  // Propagate worker stage transitions (JoiningWifi -> Pulling -> Pushing) to the status bar.
  if (!job->cancelRequested.load(std::memory_order_acquire) && !resultApplied) {
    const AutoSyncStage workerStage = job->stage.load(std::memory_order_acquire);
    const AutoSyncStage shownStage = displayStage.load(std::memory_order_acquire);
    if (workerStage != shownStage && workerStage != AutoSyncStage::Idle) {
      displayStage.store(workerStage, std::memory_order_release);
      if (indicatorDrawn.load(std::memory_order_acquire) && !overlayOpen) {
        needsRepaint = true;
      }
    }
  }

  // Evaluate pullResult even if the worker already timed out on cmdSem and closed Wi-Fi
  // (e.g. while an overlay was open): JumpToRemote does not need Wi-Fi anymore.
  if (job->pullReady.load(std::memory_order_acquire) && !pullConsumed &&
      !job->cancelRequested.load(std::memory_order_acquire) && !overlayOpen && epub && getPosition) {
    RenderLock lock(RenderLock::Mode::Try);
    if (!lock.ownsLock()) return needsRepaint;

    const CrossPointPosition currentPosition = getPosition(ctx);
    // Release RenderLock before XHTML/Expat progress mapping: on the loop task the
    // render task is idle until loop() calls requestUpdate().
    lock.unlock();

    if (currentPosition.spineIndex != initialSpineIndex || currentPosition.pageNumber != initialPageNumber) {
      userMovedSinceOpen = true;
    }
    pullConsumed = true;

    const syncEngine::Pull& pull = job->pullResult;
    const float intra = (currentPosition.totalPages > 1) ? static_cast<float>(currentPosition.pageNumber) /
                                                               static_cast<float>(currentPosition.totalPages - 1)
                                                         : 0.0f;
    const float localPct = epub->calculateProgress(currentPosition.spineIndex, intra);

    ProgressComparison comparison = ProgressComparison::Unknown;
    CrossPointPosition remotePos{};
    float remotePct = 0.0f;

    if (pull.result == KOReaderSyncClient::NOT_FOUND) {
      comparison = ProgressComparison::LocalAhead;
    } else {
      const KOReaderProgress* chosen = &pull.remote;
      remotePos = mapRemoteProgress(epub, renderer, pull.remote, currentPosition);
      if (pull.alternate.has_value()) {
        const CrossPointPosition altPos = mapRemoteProgress(epub, renderer, *pull.alternate, currentPosition);
        if (selectRemoteRecord(remotePos, pull.remote.percentage, altPos, pull.alternate->percentage) ==
            RemoteRecordChoice::Alternate) {
          chosen = &(*pull.alternate);
          remotePos = altPos;
        }
      }
      remotePct = chosen->percentage;
      comparison = compareProgress(currentPosition, localPct, remotePos, remotePct);
    }

    const AutoSyncAction action = decide(comparison, userMovedSinceOpen);
    LOG_INF("AUTOSYNC", "Compare=%d action=%s moved=%d local=%d/%d(%.2f%%) remote=%d/%d(%.2f%%)",
            static_cast<int>(comparison), actionName(action), userMovedSinceOpen ? 1 : 0, currentPosition.spineIndex,
            currentPosition.pageNumber, static_cast<double>(localPct * 100.0f), remotePos.spineIndex,
            remotePos.pageNumber, static_cast<double>(remotePct * 100.0f));

    JobState expected = JobState::PullReady;
    switch (action) {
      case AutoSyncAction::JumpToRemote: {
        job->command.store(WorkerCommand::Finish, std::memory_order_release);
        if (job->state.compare_exchange_strong(expected, JobState::Finishing, std::memory_order_acq_rel)) {
          xSemaphoreGive(job->cmdSem);
        }

        ProgressChangeResult jump;
        jump.spineIndex = remotePos.spineIndex;
        jump.page = remotePos.pageNumber;
        jump.totalPages = remotePos.totalPages;
        jump.hasSavedProgress = false;
        jump.hasVisibleTextOffset = remotePos.hasVisibleTextOffset;
        jump.visibleTextOffset = remotePos.visibleTextOffset;

        displayStage.store(AutoSyncStage::Idle, std::memory_order_release);
        indicatorDrawn.store(false, std::memory_order_release);
        toastTimerStarted.store(false, std::memory_order_release);
        toastActive.store(true, std::memory_order_release);
        resultApplied = true;

        if (applyJump) applyJump(ctx, jump);
        return false;
      }
      case AutoSyncAction::PushLocal: {
        const SavedProgressPosition saved = ProgressMapper::toSavedProgress(epub, currentPosition);
        job->uploadPayload = syncEngine::localProgress(pull.documentHash, bookPath, epub.get(), currentPosition, saved);
        job->command.store(WorkerCommand::Push, std::memory_order_release);
        if (job->state.compare_exchange_strong(expected, JobState::RunningPush, std::memory_order_acq_rel)) {
          displayStage.store(AutoSyncStage::Pushing, std::memory_order_release);
          if (indicatorDrawn.load(std::memory_order_acquire)) needsRepaint = true;
          xSemaphoreGive(job->cmdSem);
        } else {
          LOG_INF("AUTOSYNC", "Worker closed Wi-Fi before PushLocal; deferred to Sync on Sleep");
        }
        break;
      }
      case AutoSyncAction::None: {
        job->command.store(WorkerCommand::Finish, std::memory_order_release);
        if (job->state.compare_exchange_strong(expected, JobState::Finishing, std::memory_order_acq_rel)) {
          xSemaphoreGive(job->cmdSem);
        }
        break;
      }
    }
  }

  const JobState st = job->state.load(std::memory_order_acquire);
  const bool doneWithPull = !job->pullReady.load(std::memory_order_acquire) || pullConsumed ||
                            job->cancelRequested.load(std::memory_order_acquire);
  if (st == JobState::Finished && doneWithPull) {
    job.reset();
    displayStage.store(AutoSyncStage::Idle, std::memory_order_release);
    if (!overlayOpen && indicatorDrawn.exchange(false, std::memory_order_acq_rel) && !resultApplied) {
      needsRepaint = true;
    }
  }

  return needsRepaint;
}

void AutoSyncOnOpen::onUserMoved() {
  userMovedSinceOpen = true;
  toastActive.store(false, std::memory_order_release);
  toastTimerStarted.store(false, std::memory_order_release);
}

void AutoSyncOnOpen::cancelAndWait(const uint32_t maxWaitMs) {
  armed = false;
  displayStage.store(AutoSyncStage::Idle, std::memory_order_release);
  indicatorDrawn.store(false, std::memory_order_release);
  toastActive.store(false, std::memory_order_release);
  toastTimerStarted.store(false, std::memory_order_release);

  if (!job) return;

  job->cancelRequested.store(true, std::memory_order_release);
  xSemaphoreGive(job->cmdSem);

  if (job->state.load(std::memory_order_acquire) != JobState::Finished) {
    if (xSemaphoreTake(job->doneSem, pdMS_TO_TICKS(maxWaitMs)) != pdTRUE) {
      job->skipWifiTeardown.store(true, std::memory_order_release);
      LOG_INF("AUTOSYNC", "Worker still unwinding after %lu ms; detaching safely",
              static_cast<unsigned long>(maxWaitMs));
    }
  }
  job.reset();
}

}  // namespace dcna

#endif
