#pragma once

#include <atomic>

#include <SDL.h>

#include "audio/music_stream.h"
#include "audio/sound_decoder.h"

namespace audio {

// Plays the music and, over it, one sound at a time. SDL can only open the audio of the Wii U once,
// so both are mixed here. Only the main thread can use it.
class Speaker {
public:
   // On the Wii U, the music of the loading screen goes on until the app opens the audio.
   Speaker();
   ~Speaker();
   Speaker(const Speaker &) = delete;
   Speaker &operator=(const Speaker &) = delete;

   // Replaces the sound that is playing. Returns false when the console does not let it play.
   bool play(Samples samples);
   void stop();
   bool isPlaying() const;

   // When the music comes back, it goes on from where it was.
   void setMusicOn(bool isOn);

   // Stops the music and the sound where they are.
   void setPaused(bool shouldPause);

private:
   static void SDLCALL fill(void *speaker, Uint8 *output, int byteCount);

   bool open();
   void mix(int16_t *output, size_t frameCount);

   MusicStream music;
   std::atomic<bool> isMusicOn{false};
   std::atomic<bool> isSoundPlaying{false};
   bool isPaused = false;

   // Only the audio thread changes it.
   float musicVolume = 0;

   // The audio thread uses them: lock the device before changing them.
   Samples sound;
   size_t soundPosition = 0;

   // Zero while the console does not let it open: every sound tries again.
   SDL_AudioDeviceID device = 0;
};

} // namespace audio
