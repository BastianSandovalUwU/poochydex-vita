#include "network.h"

#include <chrono>
#include <mutex>
#include <thread>

#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/sysmodule.h>

namespace network {

namespace {

constexpr int kNetworkMemoryBytes = 1024 * 1024;
constexpr std::chrono::milliseconds kCheckInterval{100};
constexpr std::chrono::seconds kLongestWait{10};

alignas(64) unsigned char networkMemory[kNetworkMemoryBytes];

// Held during each attempt to connect.
std::mutex connectionMutex;

SceNetCtlState currentState()
{
   int state = SCE_NETCTL_STATE_DISCONNECTED;
   if (sceNetCtlInetGetState(&state) < 0) return SCE_NETCTL_STATE_DISCONNECTED;
   return static_cast<SceNetCtlState>(state);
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
   const auto deadline = std::chrono::steady_clock::now() + kLongestWait;
   while (currentState() == SCE_NETCTL_STATE_CONNECTING ||
          currentState() == SCE_NETCTL_STATE_FINALIZING) {
      if (std::chrono::steady_clock::now() >= deadline) break;
      std::this_thread::sleep_for(kCheckInterval);
   }
   return isConnected();
}

bool waitForConnection()
{
   std::lock_guard<std::mutex> lock(connectionMutex);
   return isConnected();
}

// Asked every time, because the connection is lost while the console sleeps.
bool isConnected()
{
   return currentState() == SCE_NETCTL_STATE_CONNECTED;
}

} // namespace network
