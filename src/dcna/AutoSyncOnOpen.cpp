#if CUSTOM_DCNA_FEATURES

#include "AutoSyncOnOpen.h"

#include <Arduino.h>
#include <Epub.h>
#include <GfxRenderer.h>
#include <HalMemory.h>
#include <HalPowerManager.h>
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
#include "SavedWifiJoin.h"
#include "WifiCredentialStore.h"
#include "activities/ActivityResult.h"
#include "activities/RenderLock.h"
#include "network/WifiPowerSaveGuard.h"
#include "sync/SyncEngine.h"

namespace dcna {
namespace {

// 12 KB internal stack: KOReaderDocumentId::calculate holds a 1 KB stack buffer,
// and wolfSSL TLS 1.3 + SecureHttpClient + ArduinoJson + lwIP frames peak near 7-8 KB.
// Logged via uxTaskGetStackHighWaterMark() on every run.
constexpr uint32_t WORKER_STACK_BYTES = 12288;
constexpr uint32_t TOAST_DURATION_MS = 3000;
constexpr uint32_t CMD_WAIT_CAP_MS = 2000;
constexpr uint32_t HTTP_REQUEST_TIMEOUT_CAP_MS = 6000;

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
  std::atomic<JobState> state{JobState::Idle};
  WorkerCommand command = WorkerCommand::Finish;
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

void runWorker(AutoSyncJob& job) {
  logHeap("before_wifi");

  const bool wifiConnected = joinSavedWifi(job.startedMs, AUTO_SYNC_TOTAL_TIMEOUT_MS, job.cancelRequested);
  if (!wifiConnected) {
    LOG_INF("AUTOSYNC", "Skipped network exchange: Wi-Fi unavailable or cancelled");
    stopWifiCleanly();
    logHeap("after_wifi_off");
    return;
  }

  {
    // Destroyed before stopWifiCleanly() below; esp_wifi_set_ps fails on a stopped radio.
    WifiPowerSaveGuard psGuard;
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
        job.state.store(JobState::PullReady, std::memory_order_release);
        const uint32_t rem =
            remainingBudgetMs(job.startedMs, static_cast<uint32_t>(millis()), AUTO_SYNC_TOTAL_TIMEOUT_MS);
        const uint32_t waitMs = std::min<uint32_t>(rem, CMD_WAIT_CAP_MS);
        if (waitMs > 0 && xSemaphoreTake(job.cmdSem, pdMS_TO_TICKS(waitMs)) == pdTRUE) {
          if (job.command == WorkerCommand::Push && !shouldAbortRequest(&job)) {
            const KOReaderSyncClient::Error pushErr = syncEngine::push(job.uploadPayload, makeBudget(job));
            LOG_INF("AUTOSYNC", "Background push result=%d http=%d", static_cast<int>(pushErr),
                    KOReaderSyncClient::lastHttpCode);
          }
        }
      }
    }
  }

  stopWifiCleanly();
  logHeap("after_wifi_off");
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

void AutoSyncOnOpen::prepare(const std::string& path) {
  bookPath = path;
  openStartMs = static_cast<uint32_t>(millis());
  firstPaintLogged = false;
  armed = false;
  userMovedSinceOpen = false;
  resultApplied = false;
  indicatorActive.store(false, std::memory_order_release);
  toastActive.store(false, std::memory_order_release);

  const bool suppressed = !gSuppressedPath.empty() && gSuppressedPath == path;
  gSuppressedPath.clear();

  const bool settingEnabled = SETTINGS.dcnaAutoSyncOpen != 0;
  const bool hasCredentials = KOREADER_STORE.hasCredentials();

  // Only read wifi.json when setting and credentials allow auto-sync; keeps
  // disabled opens at zero extra SD I/O.
  bool hasSavedWifi = false;
  if (settingEnabled && hasCredentials) {
    if (WIFI_STORE.getCredentialCount() == 0) {
      WIFI_STORE.loadFromFile();
    }
    hasSavedWifi = WIFI_STORE.getCredentialCount() > 0;
  }

  int batteryPercent = -1;
  uint16_t rawBattery = 0;
  if (powerManager.readBatteryPercentage(rawBattery)) {
    batteryPercent = static_cast<int>(rawBattery);
  }

  AutoSyncInputs inputs;
  inputs.settingEnabled = settingEnabled;
  inputs.hasCredentials = hasCredentials;
  inputs.hasSavedWifi = hasSavedWifi;
  inputs.batteryPercent = batteryPercent;
  inputs.alreadySyncedThisOpen = attempted || suppressed;

  attempted = true;
  const AutoSyncStart decision = shouldStart(inputs);
  if (decision != AutoSyncStart::Run) {
    LOG_INF("AUTOSYNC", "Skip on open: reason=%s battery=%d", startReasonName(decision), batteryPercent);
    return;
  }

  armed = true;
  indicatorActive.store(true, std::memory_order_release);
  LOG_INF("AUTOSYNC", "Armed background sync (battery=%d%%)", batteryPercent);
}

void AutoSyncOnOpen::noteFirstPageRendered() {
  if (firstPaintLogged) return;
  firstPaintLogged = true;
  const uint32_t elapsed = static_cast<uint32_t>(millis()) - openStartMs;
  LOG_INF("AUTOSYNC", "Open to first paint: %lu ms (setting=%u armed=%u)", static_cast<unsigned long>(elapsed),
          static_cast<unsigned>(SETTINGS.dcnaAutoSyncOpen), armed ? 1u : 0u);
}

void AutoSyncOnOpen::startWorker(const int spineIndex, const int pageNumber) {
  armed = false;
  initialSpineIndex = spineIndex;
  initialPageNumber = pageNumber;

  if (gWorkerActive.exchange(true, std::memory_order_acq_rel)) {
    LOG_INF("AUTOSYNC", "Previous sync worker still winding down; skipping");
    indicatorActive.store(false, std::memory_order_release);
    return;
  }

  // Checked heap allocation: shared ownership guarantees the worker never
  // dereferences freed memory even if onExit() times out waiting on an SDK call.
  std::shared_ptr<AutoSyncJob> newJob(new (std::nothrow) AutoSyncJob());
  if (!newJob || !newJob->cmdSem || !newJob->doneSem) {
    LOG_ERR("AUTOSYNC", "OOM allocating sync job");
    gWorkerActive.store(false, std::memory_order_release);
    indicatorActive.store(false, std::memory_order_release);
    return;
  }

  newJob->bookPath = bookPath;
  newJob->startedMs = static_cast<uint32_t>(millis());
  newJob->state.store(JobState::RunningPull, std::memory_order_release);

  auto* taskArg = new (std::nothrow) std::shared_ptr<AutoSyncJob>(newJob);
  if (!taskArg) {
    LOG_ERR("AUTOSYNC", "OOM allocating sync task arg");
    gWorkerActive.store(false, std::memory_order_release);
    indicatorActive.store(false, std::memory_order_release);
    return;
  }

  TaskHandle_t handle = nullptr;
  const BaseType_t created = xTaskCreatePinnedToCore(&workerTaskEntry, "DcnaAutoSync", WORKER_STACK_BYTES, taskArg,
                                                     tskIDLE_PRIORITY, &handle, 0);
  if (created != pdPASS) {
    LOG_ERR("AUTOSYNC", "Failed to create DcnaAutoSync task");
    delete taskArg;
    gWorkerActive.store(false, std::memory_order_release);
    indicatorActive.store(false, std::memory_order_release);
    return;
  }

  job = std::move(newJob);
  LOG_INF("AUTOSYNC", "Started background sync worker");
}

bool AutoSyncOnOpen::tick(const std::shared_ptr<Epub>& epub, GfxRenderer& renderer, const bool overlayOpen,
                          const PositionCallback getPosition, const JumpCallback applyJump, void* ctx) {
  bool needsRepaint = false;

  if (toastActive.load(std::memory_order_acquire) &&
      (static_cast<uint32_t>(millis()) - toastStartMs) >= TOAST_DURATION_MS) {
    toastActive.store(false, std::memory_order_release);
    needsRepaint = true;
  }

  if (armed) {
    RenderLock lock(RenderLock::Mode::Try);
    if (!lock.ownsLock()) return needsRepaint;
    const CrossPointPosition startPos = getPosition ? getPosition(ctx) : CrossPointPosition{};
    lock.unlock();
    startWorker(startPos.spineIndex, startPos.pageNumber);
    if (!job && !indicatorActive.load(std::memory_order_acquire)) {
      needsRepaint = true;
    }
    return needsRepaint;
  }

  if (!job) return needsRepaint;

  const JobState st = job->state.load(std::memory_order_acquire);
  switch (st) {
    case JobState::Idle:
    case JobState::RunningPull:
    case JobState::RunningPush:
    case JobState::Finishing:
      return needsRepaint;

    case JobState::PullReady: {
      if (overlayOpen || !epub || !getPosition) return needsRepaint;
      RenderLock lock(RenderLock::Mode::Try);
      if (!lock.ownsLock()) return needsRepaint;

      const CrossPointPosition currentPosition = getPosition(ctx);
      if (currentPosition.spineIndex != initialSpineIndex || currentPosition.pageNumber != initialPageNumber) {
        userMovedSinceOpen = true;
      }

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
          job->command = WorkerCommand::Finish;
          job->state.compare_exchange_strong(expected, JobState::Finishing, std::memory_order_acq_rel);
          xSemaphoreGive(job->cmdSem);

          ProgressChangeResult jump;
          jump.spineIndex = remotePos.spineIndex;
          jump.page = remotePos.pageNumber;
          jump.totalPages = remotePos.totalPages;
          jump.hasSavedProgress = false;
          jump.hasVisibleTextOffset = remotePos.hasVisibleTextOffset;
          jump.visibleTextOffset = remotePos.visibleTextOffset;

          indicatorActive.store(false, std::memory_order_release);
          toastStartMs = static_cast<uint32_t>(millis());
          toastActive.store(true, std::memory_order_release);
          resultApplied = true;

          // applyProgressChange takes its own RenderLock.
          lock.unlock();
          if (applyJump) applyJump(ctx, jump);
          return false;
        }
        case AutoSyncAction::PushLocal: {
          const SavedProgressPosition saved = ProgressMapper::toSavedProgress(epub, currentPosition);
          job->uploadPayload =
              syncEngine::localProgress(pull.documentHash, bookPath, epub.get(), currentPosition, saved);
          job->command = WorkerCommand::Push;
          if (job->state.compare_exchange_strong(expected, JobState::RunningPush, std::memory_order_acq_rel)) {
            xSemaphoreGive(job->cmdSem);
          }
          return needsRepaint;
        }
        case AutoSyncAction::None: {
          job->command = WorkerCommand::Finish;
          if (job->state.compare_exchange_strong(expected, JobState::Finishing, std::memory_order_acq_rel)) {
            xSemaphoreGive(job->cmdSem);
          }
          return needsRepaint;
        }
      }
      return needsRepaint;
    }

    case JobState::Finished: {
      job.reset();
      if (indicatorActive.exchange(false, std::memory_order_acq_rel) && !resultApplied) {
        needsRepaint = true;
      }
      return needsRepaint;
    }
  }

  return needsRepaint;
}

void AutoSyncOnOpen::onUserMoved() {
  userMovedSinceOpen = true;
  toastActive.store(false, std::memory_order_release);
}

void AutoSyncOnOpen::cancelAndWait(const uint32_t maxWaitMs) {
  armed = false;
  indicatorActive.store(false, std::memory_order_release);
  toastActive.store(false, std::memory_order_release);

  if (!job) return;

  job->cancelRequested.store(true, std::memory_order_release);
  job->command = WorkerCommand::Finish;
  xSemaphoreGive(job->cmdSem);

  if (job->state.load(std::memory_order_acquire) != JobState::Finished) {
    if (xSemaphoreTake(job->doneSem, pdMS_TO_TICKS(maxWaitMs)) != pdTRUE) {
      LOG_INF("AUTOSYNC", "Worker still unwinding after %lu ms; detaching safely",
              static_cast<unsigned long>(maxWaitMs));
    }
  }
  job.reset();
}

}  // namespace dcna

#endif
