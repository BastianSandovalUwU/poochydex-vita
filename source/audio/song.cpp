#include "song.h"

#include <algorithm>
#include <utility>

#include "audio/sound_decoder.h"
#include "decoders.h"

namespace audio {

namespace {

constexpr const char *kOggSignature = "OggS";
constexpr int kDecodedFrames = 2048;

} // namespace

class SongDecoder {
public:
   explicit SongDecoder(std::string songFile) : file(std::move(songFile)) {}
   virtual ~SongDecoder() = default;
   SongDecoder(const SongDecoder &) = delete;
   SongDecoder &operator=(const SongDecoder &) = delete;

   virtual bool open() = 0;

   // One or two.
   virtual int channelCount() const = 0;
   virtual int sampleRate() const = 0;

   // Returns how many frames it decoded: zero at the end.
   virtual int read(int16_t *samples, int frameCount) = 0;
   virtual void rewind() = 0;

protected:
   // The decoders read it while they play.
   const std::string file;
};

namespace {

class OggDecoder : public SongDecoder {
public:
   using SongDecoder::SongDecoder;

   ~OggDecoder() override
   {
      if (vorbis) stb_vorbis_close(vorbis);
   }

   bool open() override
   {
      vorbis = stb_vorbis_open_memory(reinterpret_cast<const unsigned char *>(file.data()),
                                      (int)file.size(), nullptr, nullptr);
      return vorbis != nullptr;
   }

   int channelCount() const override
   {
      return std::min(stb_vorbis_get_info(vorbis).channels, kSongChannelCount);
   }

   int sampleRate() const override
   {
      return (int)stb_vorbis_get_info(vorbis).sample_rate;
   }

   int read(int16_t *samples, int frameCount) override
   {
      return stb_vorbis_get_samples_short_interleaved(vorbis, channelCount(), samples,
                                                      frameCount * channelCount());
   }

   void rewind() override
   {
      stb_vorbis_seek_start(vorbis);
   }

private:
   stb_vorbis *vorbis = nullptr;
};

class Mp3Decoder : public SongDecoder {
public:
   using SongDecoder::SongDecoder;

   ~Mp3Decoder() override
   {
      if (isOpen) drmp3_uninit(&mp3);
   }

   bool open() override
   {
      isOpen = drmp3_init_memory(&mp3, file.data(), file.size(), nullptr);
      return isOpen;
   }

   int channelCount() const override
   {
      return (int)mp3.channels;
   }

   int sampleRate() const override
   {
      return (int)mp3.sampleRate;
   }

   int read(int16_t *samples, int frameCount) override
   {
      return (int)drmp3_read_pcm_frames_s16(&mp3, frameCount, samples);
   }

   void rewind() override
   {
      drmp3_seek_to_pcm_frame(&mp3, 0);
   }

private:
   drmp3 mp3 = {};
   bool isOpen = false;
};

std::unique_ptr<SongDecoder> createDecoder(std::string file)
{
   const std::string signature = kOggSignature;
   if (file.compare(0, signature.size(), signature) == 0) {
      return std::make_unique<OggDecoder>(std::move(file));
   }
   return std::make_unique<Mp3Decoder>(std::move(file));
}

} // namespace

std::unique_ptr<Song> Song::open(std::string file)
{
   std::unique_ptr<SongDecoder> decoder = createDecoder(std::move(file));
   int16_t firstFrame[kSongChannelCount];
   if (!decoder->open() || decoder->read(firstFrame, 1) == 0) return nullptr;
   decoder->rewind();
   AudioStreamPointer converter(SDL_NewAudioStream(AUDIO_S16SYS, (Uint8)decoder->channelCount(),
                                                   decoder->sampleRate(), AUDIO_S16SYS,
                                                   kSongChannelCount, kSampleRate));
   if (!converter) return nullptr;
   return std::unique_ptr<Song>(new Song(std::move(decoder), std::move(converter)));
}

Song::Song(std::unique_ptr<SongDecoder> openedDecoder, AudioStreamPointer newConverter)
   : decoder(std::move(openedDecoder)),
     converter(std::move(newConverter)),
     decodedSamples(kDecodedFrames * kSongChannelCount)
{
}

Song::~Song() = default;

bool Song::read(std::vector<int16_t> &samples)
{
   const int wantedBytes = (int)(samples.size() * sizeof(int16_t));
   const int bytesPerFrame = decoder->channelCount() * (int)sizeof(int16_t);
   bool hasJustRewound = false;
   while (SDL_AudioStreamAvailable(converter.get()) < wantedBytes) {
      const int frameCount = decoder->read(decodedSamples.data(), kDecodedFrames);
      if (frameCount > 0) {
         const int byteCount = frameCount * bytesPerFrame;
         if (SDL_AudioStreamPut(converter.get(), decodedSamples.data(), byteCount) != 0) {
            return false;
         }
         hasJustRewound = false;
         continue;
      }
      // A damaged file can have a beginning without any sound after it.
      if (hasJustRewound) return false;
      decoder->rewind();
      hasJustRewound = true;
   }
   return SDL_AudioStreamGet(converter.get(), samples.data(), wantedBytes) == wantedBytes;
}

} // namespace audio
