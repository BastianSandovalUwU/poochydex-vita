#include "network.h"

#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>

#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/rtc.h>
#include <psp2/sysmodule.h>

namespace network {

namespace {

constexpr int kNetworkMemoryBytes = 1024 * 1024;
constexpr std::chrono::milliseconds kCheckInterval{100};
constexpr std::chrono::seconds kLongestWait{10};
constexpr std::chrono::seconds kUpdateInterval{1};
// Longer than any frame: after such a gap between two of them, the app was not running.
constexpr std::chrono::seconds kShortestSleep{2};

alignas(64) unsigned char networkMemory[kNetworkMemoryBytes];

// Held during each attempt to connect.
std::mutex connectionMutex;

std::atomic<int> losses{0};
std::atomic<std::chrono::steady_clock::time_point> lastLoss{};

// Only used by update().
bool wasConnected = false;
std::chrono::microseconds previousFrameTime{0};
std::chrono::steady_clock::time_point nextUpdate;

SceNetCtlState currentState()
{
   int state = SCE_NETCTL_STATE_DISCONNECTED;
   if (sceNetCtlInetGetState(&state) < 0) return SCE_NETCTL_STATE_DISCONNECTED;
   return static_cast<SceNetCtlState>(state);
}

void waitWhile(bool (*isWaiting)(), std::chrono::steady_clock::time_point deadline)
{
   while (isWaiting() && std::chrono::steady_clock::now() < deadline) {
      std::this_thread::sleep_for(kCheckInterval);
   }
}

bool isConnecting()
{
   const SceNetCtlState state = currentState();
   return state == SCE_NETCTL_STATE_CONNECTING || state == SCE_NETCTL_STATE_FINALIZING;
}

bool isDisconnected()
{
   return !isConnected();
}

// Neither the sleep of the console nor the time in the LiveArea are announced to the app. The clock
// of the console is the only one that goes on meanwhile.
bool hasSleptSincePreviousFrame()
{
   SceRtcTick tick = {};
   sceRtcGetCurrentTick(&tick);
   const std::chrono::microseconds frameTime(tick.tick);
   const std::chrono::microseconds gap = frameTime - previousFrameTime;
   const bool isFirstFrame = previousFrameTime.count() == 0;
   previousFrameTime = frameTime;
   return !isFirstFrame && gap > kShortestSleep;
}

void rememberLoss()
{
   lastLoss = std::chrono::steady_clock::now();
   ++losses;
}

} // namespace

void initialize()
{
   sceSysmoduleLoadModule(SCE_SYSMODULE_NET);
   SceNetInitParam parameters = {};
   parameters.memory = networkMemory;
   parameters.size = kNetworkMemoryBytes;
   sceNetInit(&parameters);
   sceNetCtlInit();
}

void shutdown()
{
   sceNetCtlTerm();
   sceNetTerm();
   sceSysmoduleUnloadModule(SCE_SYSMODULE_NET);
}

// The system connects on its own: this only waits for it.
bool connect()
{
   std::lock_guard<std::mutex> lock(connectionMutex);
   waitWhile(isConnecting, std::chrono::steady_clock::now() + kLongestWait);
   return isConnected();
}

bool waitForConnection()
{
   std::lock_guard<std::mutex> lock(connectionMutex);
   if (losses > 0) waitWhile(isDisconnected, lastLoss.load() + kLongestWait);
   return isConnected();
}

// Asked every time, because the connection is lost while the console sleeps.
bool isConnected()
{
   return currentState() == SCE_NETCTL_STATE_CONNECTED;
}

bool update()
{
   if (hasSleptSincePreviousFrame()) {
      rememberLoss();
      wasConnected = false;
      nextUpdate = {};
   }
   if (std::chrono::steady_clock::now() < nextUpdate) return false;
   nextUpdate = std::chrono::steady_clock::now() + kUpdateInterval;

   const bool isConnectedNow = isConnected();
   if (wasConnected && !isConnectedNow) rememberLoss();
   const bool isBack = isConnectedNow && !wasConnected;
   wasConnected = isConnectedNow;
   return isBack;
}

int lossCount()
{
   return losses;
}

} // namespace network
