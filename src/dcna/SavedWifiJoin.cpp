#if CUSTOM_DCNA_FEATURES

#include "SavedWifiJoin.h"

#include <Logging.h>
#include <TrustedTime.h>
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <algorithm>
#include <climits>
#include <string>
#include <utility>
#include <vector>

#include "AutoSyncPolicy.h"
#include "WifiCredentialStore.h"

namespace dcna {
namespace {

constexpr uint32_t POLL_STEP_MS = 50;
// Measured DHCP + WPA2 join on M4P takes ~4.4 s; 7 s avoids cutting off home Wi-Fi early.
constexpr uint32_t LAST_KNOWN_SLICE_MS = 7000;
constexpr uint32_t MIN_SCAN_BUDGET_MS = 2000;

bool tryConnectNetwork(const WifiCredential& network, const uint32_t startedMs, const uint32_t totalBudgetMs,
                       const uint32_t maxSliceMs, const std::atomic<bool>& cancelFlag, const WifiPollCallback poll,
                       void* pollCtx) {
  if (poll) poll(pollCtx);
  if (cancelFlag.load(std::memory_order_acquire)) return false;
  if (remainingBudgetMs(startedMs, static_cast<uint32_t>(millis()), totalBudgetMs) == 0) return false;

  LOG_INF("DCNA_WIFI", "Joining saved network: %s", network.ssid.c_str());
  WiFi.disconnect(true, true);
  vTaskDelay(pdMS_TO_TICKS(POLL_STEP_MS));
  if (poll) poll(pollCtx);
  if (cancelFlag.load(std::memory_order_acquire)) return false;

  const uint32_t attemptStart = static_cast<uint32_t>(millis());
  if (network.password.empty()) {
    WiFi.begin(network.ssid.c_str());
  } else {
    WiFi.begin(network.ssid.c_str(), network.password.c_str());
  }

  while (!cancelFlag.load(std::memory_order_acquire)) {
    if (poll) poll(pollCtx);
    if (cancelFlag.load(std::memory_order_acquire)) break;

    const wl_status_t st = WiFi.status();
    if (st == WL_CONNECTED) {
      WIFI_STORE.setLastConnectedSsid(network.ssid);
      return true;
    }
    if (st == WL_CONNECT_FAILED || st == WL_NO_SSID_AVAIL) break;

    const uint32_t now = static_cast<uint32_t>(millis());
    if (remainingBudgetMs(startedMs, now, totalBudgetMs) == 0) break;
    if (remainingBudgetMs(attemptStart, now, maxSliceMs) == 0) break;

    vTaskDelay(pdMS_TO_TICKS(POLL_STEP_MS));
  }

  if (WiFi.status() == WL_CONNECTED && !cancelFlag.load(std::memory_order_acquire)) {
    WIFI_STORE.setLastConnectedSsid(network.ssid);
    return true;
  }
  LOG_INF("DCNA_WIFI", "Join of %s did not complete (status=%d cancel=%d)", network.ssid.c_str(),
          static_cast<int>(WiFi.status()), cancelFlag.load(std::memory_order_acquire) ? 1 : 0);
  return false;
}

std::vector<WifiCredential> scanSavedNetworks(const std::string& skipSsid, const std::string& preferredSsid,
                                              const uint32_t startedMs, const uint32_t totalBudgetMs,
                                              const std::atomic<bool>& cancelFlag, const WifiPollCallback poll,
                                              void* pollCtx) {
  std::vector<WifiCredential> picked;
  if (poll) poll(pollCtx);
  if (cancelFlag.load(std::memory_order_acquire)) return picked;

  WiFi.scanDelete();
  // Async scan so cancelFlag and the total budget can abort within 50 ms.
  const int16_t startStatus = WiFi.scanNetworks(/*async=*/true);
  if (startStatus != WIFI_SCAN_RUNNING && startStatus < 0) {
    return picked;
  }

  int16_t found = startStatus;
  while (found == WIFI_SCAN_RUNNING) {
    if (poll) poll(pollCtx);
    if (cancelFlag.load(std::memory_order_acquire) ||
        remainingBudgetMs(startedMs, static_cast<uint32_t>(millis()), totalBudgetMs) == 0) {
      WiFi.scanDelete();
      return picked;
    }
    vTaskDelay(pdMS_TO_TICKS(POLL_STEP_MS));
    found = WiFi.scanComplete();
  }

  if (found <= 0 || cancelFlag.load(std::memory_order_acquire)) {
    WiFi.scanDelete();
    return picked;
  }

  std::vector<std::pair<int32_t, WifiCredential>> inRange;
  for (int16_t i = 0; i < found; i++) {
    auto cred = WIFI_STORE.findCredential(WiFi.SSID(i).c_str());
    if (!cred) continue;
    if (!skipSsid.empty() && cred->ssid == skipSsid) continue;

    const int32_t rssi = (!preferredSsid.empty() && cred->ssid == preferredSsid) ? INT32_MAX : WiFi.RSSI(i);
    const auto same = std::find_if(inRange.begin(), inRange.end(),
                                   [&](const auto& entry) { return entry.second.ssid == cred->ssid; });
    if (same == inRange.end()) {
      inRange.emplace_back(rssi, std::move(*cred));
    } else if (rssi > same->first) {
      same->first = rssi;
    }
  }
  WiFi.scanDelete();

  picked.reserve(std::min<size_t>(inRange.size(), 2));
  for (size_t i = 0; i < inRange.size() && i < 2; i++) {
    const auto best = std::max_element(inRange.begin(), inRange.end(),
                                       [](const auto& a, const auto& b) { return a.first < b.first; });
    picked.push_back(std::move(best->second));
    best->first = INT32_MIN;
  }
  return picked;
}

}  // namespace

bool joinSavedWifi(const uint32_t startedMs, const uint32_t totalBudgetMs, const std::atomic<bool>& cancelFlag,
                   const WifiPollCallback poll, void* pollCtx) {
  if (poll) poll(pollCtx);
  if (cancelFlag.load(std::memory_order_acquire)) return false;
  if (WiFi.status() == WL_CONNECTED) {
    WiFi.setSleep(false);
    trustedtime::startSync();
    return true;
  }

  if (WIFI_STORE.getCredentialCount() == 0) {
    WIFI_STORE.loadFromFile();
  }
  const size_t savedCount = WIFI_STORE.getCredentialCount();
  if (savedCount == 0) {
    LOG_INF("DCNA_WIFI", "No saved Wi-Fi networks");
    return false;
  }
  if (remainingBudgetMs(startedMs, static_cast<uint32_t>(millis()), totalBudgetMs) == 0) return false;

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);

  bool connected = false;
  if (savedCount == 1) {
    if (auto only = WIFI_STORE.getCredentialAt(0)) {
      connected = tryConnectNetwork(*only, startedMs, totalBudgetMs, totalBudgetMs, cancelFlag, poll, pollCtx);
    }
  } else {
    const std::string lastSsid = WIFI_STORE.getLastConnectedSsid();
    std::string triedSsid;
    if (!lastSsid.empty()) {
      if (auto lastCred = WIFI_STORE.findCredential(lastSsid)) {
        triedSsid = lastCred->ssid;
        connected =
            tryConnectNetwork(*lastCred, startedMs, totalBudgetMs, LAST_KNOWN_SLICE_MS, cancelFlag, poll, pollCtx);
      }
    }

    if (!connected && !cancelFlag.load(std::memory_order_acquire) &&
        remainingBudgetMs(startedMs, static_cast<uint32_t>(millis()), totalBudgetMs) > MIN_SCAN_BUDGET_MS) {
      const std::vector<WifiCredential> candidates =
          scanSavedNetworks(triedSsid, lastSsid, startedMs, totalBudgetMs, cancelFlag, poll, pollCtx);
      for (const WifiCredential& network : candidates) {
        const uint32_t rem = remainingBudgetMs(startedMs, static_cast<uint32_t>(millis()), totalBudgetMs);
        if (rem == 0 || cancelFlag.load(std::memory_order_acquire)) break;
        if (tryConnectNetwork(network, startedMs, totalBudgetMs, rem, cancelFlag, poll, pollCtx)) {
          connected = true;
          break;
        }
      }
    }
  }

  if (!connected || cancelFlag.load(std::memory_order_acquire)) return false;

  WiFi.setSleep(false);
  trustedtime::startSync();
  return true;
}

void stopWifiCleanly() {
  if (WiFi.getMode() != WIFI_MODE_NULL) {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
  }
}

}  // namespace dcna

#endif
