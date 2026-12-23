#pragma once

#include <memory>

#include <SDL.h>

namespace audio {

struct AudioStreamDeleter {
   void operator()(SDL_AudioStream *stream) const { SDL_FreeAudioStream(stream); }
};

// Converts samples to another format, or keeps them until they are needed.
using AudioStreamPointer = std::unique_ptr<SDL_AudioStream, AudioStreamDeleter>;

} // namespace audio
