#pragma once

#if CUSTOM_DCNA_FEATURES

#include <CrossPointPosition.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>

#include "AutoSyncPolicy.h"

class Epub;
class GfxRenderer;
class MappedInputManager;
struct ProgressChangeResult;

namespace dcna {

struct AutoSyncJob;

// Background progress sync triggered once when an EPUB opens (including wake
// from deep sleep). Renders the local page immediately and runs Wi-Fi + KOSync
// on a low-priority worker task; all Epub/Section/UI work stays on the main
// loop/render tasks.
class AutoSyncOnOpen {
 public:
  using PositionCallback = CrossPointPosition (*)(void* ctx);
  using JumpCallback = void (*)(void* ctx, const ProgressChangeResult& jump);

  AutoSyncOnOpen() = default;
  ~AutoSyncOnOpen();

  AutoSyncOnOpen(const AutoSyncOnOpen&) = delete;
  AutoSyncOnOpen& operator=(const AutoSyncOnOpen&) = delete;

  // Evaluates AutoSyncPolicy::shouldStart without starting Wi-Fi or spawning a
  // task. Call from EpubReaderActivity::loadBook().
  void prepare(const std::string& path);

  // Logs open-to-first-paint duration once and draws the 3s sync toast if active.
  // Call from EpubReaderActivity::renderBook() under RenderLock.
  void onPageRendered(GfxRenderer& renderer);

  // Shows live sync stage + "[Hủy]" in the status bar title while syncing, if
  // the text lane is visible. Call from EpubReaderActivity::renderStatusBar().
  void decorateStatusTitle(std::string& title, bool textLaneVisible) const;

  // Consumes a tap on the bottom status bar "[Hủy]" strip while syncing to
  // cancel immediately without turning a page.
  bool handleCancelInput(const GfxRenderer& renderer, const MappedInputManager& input);

  // Drives worker start (after first paint), PullReady evaluation, stage
  // repaint, and toast timeout on the main loop task. Returns true to repaint.
  bool tick(const std::shared_ptr<Epub>& epub, GfxRenderer& renderer, bool overlayOpen, PositionCallback getPosition,
            JumpCallback applyJump, void* ctx);

  // Records manual navigation so an arriving RemoteAhead result never jerks the page.
  void onUserMoved();

  // Cooperatively cancels any in-flight worker and waits up to maxWaitMs.
  // Safe to call from both prepareForSleep() and onExit().
  void cancelAndWait(uint32_t maxWaitMs = 2000);

  // One-shot suppression when returning to the same book from manual KOReaderSyncActivity.
  static void suppressNextOpen(const std::string& path);
  static void clearSuppression();

  // True while a background open-sync worker task is running or unwinding.
  static bool isWorkerActive();

 private:
  void startWorker(int spineIndex, int pageNumber);

  std::string bookPath;
  uint32_t openStartMs = 0;
  bool firstPaintLogged = false;
  bool attempted = false;
  bool armed = false;
  bool userMovedSinceOpen = false;
  bool resultApplied = false;
  bool pullConsumed = false;
  int initialSpineIndex = -1;
  int initialPageNumber = -1;
  std::atomic<uint32_t> toastStartMs{0};
  std::atomic<bool> toastTimerStarted{false};
  std::atomic<AutoSyncStage> displayStage{AutoSyncStage::Idle};
  mutable std::atomic<bool> indicatorDrawn{false};
  std::atomic<bool> toastActive{false};
  std::shared_ptr<AutoSyncJob> job;
};

}  // namespace dcna

#endif
