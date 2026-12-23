#pragma once

#include <SDL.h>

#include "audio/sound_decoder.h"

namespace audio {

// Plays one sound at a time. Only the main thread can use it.
class Speaker {
public:
   Speaker() = default;
   ~Speaker();
   Speaker(const Speaker &) = delete;
   Speaker &operator=(const Speaker &) = delete;

   // Replaces the sound that is playing. Returns false when the console does not let it play.
   bool play(const Samples &samples);
   void stop();
   bool isPlaying() const;

private:
   bool open();

   // Zero until the first sound, so that it does not delay the start of the app.
   SDL_AudioDeviceID device = 0;
};

} // namespace audio
