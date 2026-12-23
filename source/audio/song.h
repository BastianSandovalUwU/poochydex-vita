#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "audio/pointers.h"

namespace audio {

constexpr int kSongChannelCount = 2;

class SongDecoder;

// Decodes a song little by little, again and again.
class Song {
public:
   // Ogg Vorbis or MP3. Empty when the file is not a song that can be played.
   static std::unique_ptr<Song> open(std::string file);
   ~Song();

   // Fills all the samples: both channels by turns, at kSampleRate. Returns false when it cannot
   // go on.
   bool read(std::vector<int16_t> &samples);

private:
   Song(std::unique_ptr<SongDecoder> openedDecoder, AudioStreamPointer newConverter);

   std::unique_ptr<SongDecoder> decoder;
   AudioStreamPointer converter;
   std::vector<int16_t> decodedSamples;
};

} // namespace audio
