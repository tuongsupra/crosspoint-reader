#pragma once

#if CUSTOM_DCNA_FEATURES

#include <CrossPointPosition.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>

class Epub;
class GfxRenderer;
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

  // Logs open-to-first-paint duration once. Call from EpubReaderActivity::renderBook().
  void noteFirstPageRendered();

  // Drives worker start (after first paint), PullReady evaluation, and toast
  // timeout on the main loop task. Returns true when the reader should repaint.
  bool tick(const std::shared_ptr<Epub>& epub, GfxRenderer& renderer, bool overlayOpen, PositionCallback getPosition,
            JumpCallback applyJump, void* ctx);

  // Records manual navigation so an arriving RemoteAhead result never jerks the page.
  void onUserMoved();

  // Cooperatively cancels any in-flight worker and waits up to maxWaitMs.
  // Safe to call from both prepareForSleep() and onExit().
  void cancelAndWait(uint32_t maxWaitMs = 2000);

  // Thread-safe indicators read by EpubReaderActivity::renderStatusBar()/renderBook().
  bool showStatusIndicator() const { return indicatorActive.load(std::memory_order_acquire); }
  bool showingToast() const { return toastActive.load(std::memory_order_acquire); }

  // One-shot suppression when returning to the same book from manual KOReaderSyncActivity.
  static void suppressNextOpen(const std::string& path);
  static void clearSuppression();

 private:
  void startWorker(int spineIndex, int pageNumber);

  std::string bookPath;
  uint32_t openStartMs = 0;
  bool firstPaintLogged = false;
  bool attempted = false;
  bool armed = false;
  bool userMovedSinceOpen = false;
  bool resultApplied = false;
  int initialSpineIndex = -1;
  int initialPageNumber = -1;
  uint32_t toastStartMs = 0;
  std::atomic<bool> indicatorActive{false};
  std::atomic<bool> toastActive{false};
  std::shared_ptr<AutoSyncJob> job;
};

}  // namespace dcna

#endif
