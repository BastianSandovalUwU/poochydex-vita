#include "worker_thread.h"

#include <psp2/kernel/threadmgr.h>

namespace platform {

namespace {

// The main loop runs at 160. Higher numbers mean lower priority.
constexpr int kWorkerPriority = 170;

} // namespace

void lowerCurrentThreadPriority()
{
   sceKernelChangeThreadPriority(sceKernelGetThreadId(), kWorkerPriority);
}

} // namespace platform
