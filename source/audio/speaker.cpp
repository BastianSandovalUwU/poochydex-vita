#include "speaker.h"

#include <algorithm>
#include <cstdint>

#include "audio/song.h"

namespace audio {

namespace {

constexpr Uint16 kBufferedFrames = 1024;

// From 0 to 1. The cries are much louder than the song of the app.
constexpr float kMusicVolume = 0.5f;
constexpr float kMusicVolumeUnderSound = 0.2f;
// A sudden change of volume would be heard as a click.
constexpr float kFadeSeconds = 0.4f;
constexpr float kVolumeStep = kMusicVolume / (kFadeSeconds * kSampleRate);

} // namespace

Speaker::Speaker()
{
   open();
}

Speaker::~Speaker()
{
   if (device == 0) return;
   SDL_CloseAudioDevice(device);
   SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

bool Speaker::play(Samples samples)
{
   if (!open()) return false;
   SDL_LockAudioDevice(device);
   sound.swap(samples);
   soundPosition = 0;
   isSoundPlaying = true;
   SDL_UnlockAudioDevice(device);
   return true;
}

void Speaker::stop()
{
   if (!isSoundPlaying) return;
   SDL_LockAudioDevice(device);
   soundPosition = sound.size();
   isSoundPlaying = false;
   SDL_UnlockAudioDevice(device);
}

bool Speaker::isPlaying() const
{
   return isSoundPlaying;
}

void Speaker::setMusicOn(bool isOn)
{
   isMusicOn = isOn;
}

void Speaker::setPaused(bool shouldPause)
{
   if (isPaused == shouldPause) return;
   isPaused = shouldPause;
   if (device != 0) SDL_PauseAudioDevice(device, isPaused);
}

bool Speaker::open()
{
   if (device != 0) return true;
   if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;

   SDL_AudioSpec wantedFormat = {};
   wantedFormat.freq = kSampleRate;
   wantedFormat.format = AUDIO_S16SYS;
   wantedFormat.channels = kSongChannelCount;
   wantedFormat.samples = kBufferedFrames;
   wantedFormat.callback = &Speaker::fill;
   wantedFormat.userdata = this;
   device = SDL_OpenAudioDevice(nullptr, SDL_FALSE, &wantedFormat, nullptr, 0);
   if (device == 0) {
      SDL_QuitSubSystem(SDL_INIT_AUDIO);
      return false;
   }
   SDL_PauseAudioDevice(device, isPaused);
   return true;
}

void Speaker::fill(void *speaker, Uint8 *output, int byteCount)
{
   const size_t frameCount = byteCount / (kSongChannelCount * sizeof(int16_t));
   static_cast<Speaker *>(speaker)->mix(reinterpret_cast<int16_t *>(output), frameCount);
}

void Speaker::mix(int16_t *output, size_t frameCount)
{
   const size_t sampleCount = frameCount * kSongChannelCount;
   const bool isMusicHeard = isMusicOn || musicVolume > 0;
   const size_t readySampleCount = isMusicHeard ? music.take(output, sampleCount) : 0;
   std::fill(output + readySampleCount, output + sampleCount, 0);

   const float audibleVolume = isSoundPlaying ? kMusicVolumeUnderSound : kMusicVolume;
   const float wantedVolume = isMusicOn ? audibleVolume : 0;
   for (size_t frameIndex = 0; frameIndex < frameCount; ++frameIndex) {
      musicVolume += std::clamp(wantedVolume - musicVolume, -kVolumeStep, kVolumeStep);
      const int soundSample = soundPosition < sound.size() ? sound[soundPosition++] : 0;
      for (int channel = 0; channel < kSongChannelCount; ++channel) {
         int16_t &sample = output[frameIndex * kSongChannelCount + channel];
         const int mixedSample = (int)(sample * musicVolume) + soundSample;
         sample = (int16_t)std::clamp<int>(mixedSample, INT16_MIN, INT16_MAX);
      }
   }
   isSoundPlaying = soundPosition < sound.size();
}

} // namespace audio
