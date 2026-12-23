#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <thread>

#include "audio/pointers.h"

namespace audio {

// The music of the app: a song of the user, or the one that the app has inside. A thread keeps its
// next seconds ready, because the audio thread of SDL has a small stack and must not wait.
class MusicStream {
public:
   MusicStream();
   ~MusicStream();
   MusicStream(const MusicStream &) = delete;
   MusicStream &operator=(const MusicStream &) = delete;

   // Returns how many samples were ready, at most the ones that were asked for: both channels by
   // turns, at kSampleRate. The audio thread calls it.
   size_t take(int16_t *samples, size_t sampleCount);

private:
   void runWorker();
   bool isFull();

   // Protects the samples that are ready.
   std::mutex mutex;
   AudioStreamPointer readySamples;
   std::atomic<bool> isStopping{false};

   std::thread worker;
};

} // namespace audio
