#include "music_stream.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "audio/built_in_song.h"
#include "audio/song.h"
#include "audio/sound_decoder.h"
#include "cache/sd_cache.h"
#include "platform/worker_thread.h"

namespace audio {

namespace {

constexpr const char *kUserSongPaths[] = {"music.ogg", "music.mp3"};
// The whole file stays in memory.
constexpr size_t kMaximumSongBytes = 20 * 1024 * 1024;

// Enough for when the threads that decode pictures leave no time for this one.
constexpr int kReadySeconds = 2;
constexpr int kReadyBytes =
   kReadySeconds * kSampleRate * kSongChannelCount * (int)sizeof(int16_t);
constexpr size_t kBlockFrames = 4096;
constexpr Uint32 kCheckMilliseconds = 100;

std::unique_ptr<Song> openSong()
{
   for (const char *path : kUserSongPaths) {
      std::string file;
      if (!cache::readFile(path, file, kMaximumSongBytes)) continue;
      std::unique_ptr<Song> song = Song::open(std::move(file));
      if (song) return song;
   }
   return Song::open(builtInSong());
}

} // namespace

MusicStream::MusicStream()
   : readySamples(SDL_NewAudioStream(AUDIO_S16SYS, kSongChannelCount, kSampleRate, AUDIO_S16SYS,
                                     kSongChannelCount, kSampleRate)),
     worker(&MusicStream::runWorker, this)
{
}

MusicStream::~MusicStream()
{
   isStopping = true;
   worker.join();
}

size_t MusicStream::take(int16_t *samples, size_t sampleCount)
{
   std::lock_guard<std::mutex> lock(mutex);
   const int readBytes = SDL_AudioStreamGet(readySamples.get(), samples,
                                            (int)(sampleCount * sizeof(int16_t)));
   return std::max(readBytes, 0) / sizeof(int16_t);
}

bool MusicStream::isFull()
{
   std::lock_guard<std::mutex> lock(mutex);
   return SDL_AudioStreamAvailable(readySamples.get()) >= kReadyBytes;
}

void MusicStream::runWorker()
{
   platform::lowerCurrentThreadPriority();
   const std::unique_ptr<Song> song = openSong();
   if (!song) return;

   std::vector<int16_t> samples(kBlockFrames * kSongChannelCount);
   while (!isStopping) {
      if (isFull()) {
         SDL_Delay(kCheckMilliseconds);
         continue;
      }
      if (!song->read(samples)) return;
      std::lock_guard<std::mutex> lock(mutex);
      SDL_AudioStreamPut(readySamples.get(), samples.data(),
                         (int)(samples.size() * sizeof(int16_t)));
   }
}

} // namespace audio
