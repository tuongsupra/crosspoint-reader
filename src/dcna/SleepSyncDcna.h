#pragma once

#if CUSTOM_DCNA_FEATURES

class GfxRenderer;
class HalGPIO;

namespace dcna {

// Fast, cancellable Wi-Fi join for sleep plugin events: connects to the last
// known network first without scanning, shows live status + cancel hint when
// showPopup is true, and aborts within ~50 ms on a fresh tap or key press.
bool joinWifiForSleepDcna(GfxRenderer& renderer, HalGPIO& gpio, bool showPopup);

// Runs Sync on Sleep BEFORE the sleep cover is drawn, with live stage status
// ("Đang kết nối Wi-Fi..." -> "Đã kết nối - Đang đồng bộ..." -> "Đang tải tiến độ lên...")
// and tap/key cancel (max 30 s). Skips the 404 bookmarks probe when Sync Clippings
// is disabled. Restores the framebuffer when preserveFramebuffer is true (Quick Resume
// and transparent sleep modes), and repaints it when repaintRestoredFrame is true.
void runSleepSyncWithStatus(GfxRenderer& renderer, HalGPIO& gpio, bool allowNetwork, bool preserveFramebuffer,
                            bool repaintRestoredFrame);

}  // namespace dcna

#endif
