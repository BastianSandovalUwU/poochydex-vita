#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace audio {

constexpr int kSampleRate = 48000;

// A sound with one channel, at kSampleRate.
using Samples = std::vector<int16_t>;

// Reads Ogg Vorbis, MP3, and WAV files, and tells them apart by their contents. Returns nothing
// when the file is damaged. Slow: call it only from a worker thread.
Samples decodeSound(const std::string &file);

} // namespace audio
