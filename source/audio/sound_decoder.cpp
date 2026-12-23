#include "sound_decoder.h"

#include <algorithm>
#include <cstdlib>
#include <memory>

#include <SDL.h>

#include "decoders.h"

namespace audio {

namespace {

constexpr const char *kOggSignature = "OggS";
constexpr const char *kWavSignature = "RIFF";
constexpr int kChannelCount = 1;

struct AudioStreamDeleter {
   void operator()(SDL_AudioStream *stream) const { SDL_FreeAudioStream(stream); }
};
using AudioStreamPointer = std::unique_ptr<SDL_AudioStream, AudioStreamDeleter>;

struct SoundFormat {
   SDL_AudioFormat sampleFormat = AUDIO_S16SYS;
   int channelCount = 0;
   int sampleRate = 0;
};

bool startsWith(const std::string &file, const std::string &signature)
{
   return file.compare(0, signature.size(), signature) == 0;
}

Samples convert(const void *sound, size_t byteCount, const SoundFormat &format)
{
   const AudioStreamPointer stream(
      SDL_NewAudioStream(format.sampleFormat, (Uint8)format.channelCount, format.sampleRate,
                         AUDIO_S16SYS, kChannelCount, kSampleRate));
   if (!stream || SDL_AudioStreamPut(stream.get(), sound, (int)byteCount) != 0) return {};
   SDL_AudioStreamFlush(stream.get());

   Samples samples(SDL_AudioStreamAvailable(stream.get()) / sizeof(int16_t));
   const int readBytes = SDL_AudioStreamGet(stream.get(), samples.data(),
                                            (int)(samples.size() * sizeof(int16_t)));
   samples.resize(std::max(readBytes, 0) / sizeof(int16_t));
   return samples;
}

Samples decodeOgg(const std::string &file)
{
   SoundFormat format;
   short *sound = nullptr;
   const int frameCount =
      stb_vorbis_decode_memory(reinterpret_cast<const unsigned char *>(file.data()),
                               (int)file.size(), &format.channelCount, &format.sampleRate, &sound);
   if (frameCount <= 0) return {};
   const Samples samples =
      convert(sound, (size_t)frameCount * format.channelCount * sizeof(short), format);
   std::free(sound);
   return samples;
}

Samples decodeWav(const std::string &file)
{
   SDL_AudioSpec description;
   Uint8 *sound = nullptr;
   Uint32 byteCount = 0;
   SDL_RWops *reader = SDL_RWFromConstMem(file.data(), (int)file.size());
   if (!SDL_LoadWAV_RW(reader, SDL_TRUE, &description, &sound, &byteCount)) return {};
   const Samples samples =
      convert(sound, byteCount, {description.format, description.channels, description.freq});
   SDL_FreeWAV(sound);
   return samples;
}

Samples decodeMp3(const std::string &file)
{
   drmp3_config description = {};
   drmp3_uint64 frameCount = 0;
   drmp3_int16 *sound = drmp3_open_memory_and_read_pcm_frames_s16(
      file.data(), file.size(), &description, &frameCount, nullptr);
   if (!sound) return {};
   const Samples samples =
      convert(sound, (size_t)frameCount * description.channels * sizeof(drmp3_int16),
              {AUDIO_S16SYS, (int)description.channels, (int)description.sampleRate});
   drmp3_free(sound, nullptr);
   return samples;
}

} // namespace

Samples decodeSound(const std::string &file)
{
   if (startsWith(file, kOggSignature)) return decodeOgg(file);
   if (startsWith(file, kWavSignature)) return decodeWav(file);
   return decodeMp3(file);
}

} // namespace audio
