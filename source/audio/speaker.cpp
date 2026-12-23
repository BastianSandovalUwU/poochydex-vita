#include "speaker.h"

namespace audio {

namespace {

constexpr Uint16 kBufferedSamples = 1024;

} // namespace

Speaker::~Speaker()
{
   if (device == 0) return;
   SDL_CloseAudioDevice(device);
   SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

bool Speaker::play(const Samples &samples)
{
   if (!open()) return false;
   stop();
   return SDL_QueueAudio(device, samples.data(), (Uint32)(samples.size() * sizeof(int16_t))) == 0;
}

void Speaker::stop()
{
   if (device != 0) SDL_ClearQueuedAudio(device);
}

bool Speaker::isPlaying() const
{
   return device != 0 && SDL_GetQueuedAudioSize(device) > 0;
}

bool Speaker::open()
{
   if (device != 0) return true;
   if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;

   SDL_AudioSpec wantedFormat = {};
   wantedFormat.freq = kSampleRate;
   wantedFormat.format = AUDIO_S16SYS;
   wantedFormat.channels = 1;
   wantedFormat.samples = kBufferedSamples;
   device = SDL_OpenAudioDevice(nullptr, SDL_FALSE, &wantedFormat, nullptr, 0);
   if (device == 0) {
      SDL_QuitSubSystem(SDL_INIT_AUDIO);
      return false;
   }
   SDL_PauseAudioDevice(device, SDL_FALSE);
   return true;
}

} // namespace audio
