#include <atomic>
#include <new>

#include <openssl/crypto.h>
#include <psp2/kernel/threadmgr.h>

// The locks of OpenSSL, without objects of the kernel. Each original one takes several semaphores,
// and every certificate has several locks: the console runs out of semaphores before all the
// certificates are read. The linker puts these in the place of the original ones.
namespace {

// The value of a lock is its number of readers, or kHeldByWriter.
using Lock = std::atomic<int>;
constexpr int kFree = 0;
constexpr int kHeldByWriter = -1;

// OpenSSL only holds them for a moment.
constexpr SceUInt kWaitMicroseconds = 50;

} // namespace

extern "C" {

CRYPTO_RWLOCK *__wrap_CRYPTO_THREAD_lock_new()
{
   return new (std::nothrow) Lock(kFree);
}

void __wrap_CRYPTO_THREAD_lock_free(CRYPTO_RWLOCK *lock)
{
   delete static_cast<Lock *>(lock);
}

int __wrap_CRYPTO_THREAD_read_lock(CRYPTO_RWLOCK *lockPointer)
{
   if (!lockPointer) return 0;
   Lock &lock = *static_cast<Lock *>(lockPointer);
   int readerCount = lock.load(std::memory_order_relaxed);
   while (true) {
      if (readerCount == kHeldByWriter) {
         sceKernelDelayThread(kWaitMicroseconds);
         readerCount = lock.load(std::memory_order_relaxed);
      } else if (lock.compare_exchange_weak(readerCount, readerCount + 1,
                                            std::memory_order_acquire,
                                            std::memory_order_relaxed)) {
         return 1;
      }
   }
}

int __wrap_CRYPTO_THREAD_write_lock(CRYPTO_RWLOCK *lockPointer)
{
   if (!lockPointer) return 0;
   Lock &lock = *static_cast<Lock *>(lockPointer);
   int currentValue = kFree;
   while (!lock.compare_exchange_weak(currentValue, kHeldByWriter, std::memory_order_acquire,
                                      std::memory_order_relaxed)) {
      if (currentValue != kFree) sceKernelDelayThread(kWaitMicroseconds);
      currentValue = kFree;
   }
   return 1;
}

int __wrap_CRYPTO_THREAD_unlock(CRYPTO_RWLOCK *lockPointer)
{
   if (!lockPointer) return 0;
   Lock &lock = *static_cast<Lock *>(lockPointer);
   if (lock.load(std::memory_order_relaxed) == kHeldByWriter) {
      lock.store(kFree, std::memory_order_release);
   } else {
      lock.fetch_sub(1, std::memory_order_release);
   }
   return 1;
}

} // extern "C"
