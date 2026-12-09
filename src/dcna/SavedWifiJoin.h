#pragma once

#if CUSTOM_DCNA_FEATURES

#include <atomic>
#include <cstdint>

namespace dcna {

// Joins a saved Wi-Fi network without UI within the remaining total budget,
// polling cancelFlag cooperatively so callers can exit cleanly.
// Returns true when WL_CONNECTED (with modem sleep disabled and SNTP started).
bool joinSavedWifi(uint32_t startedMs, uint32_t totalBudgetMs, const std::atomic<bool>& cancelFlag);

// Disconnects and powers down the Wi-Fi radio cleanly so reading incurs no radio drain.
void stopWifiCleanly();

}  // namespace dcna

#endif
