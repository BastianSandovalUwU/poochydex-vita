#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "api/cry_loader.h"
#include "api/load_failure.h"
#include "audio/speaker.h"

namespace ui {

// Plays the cries of the Pokemon in the detail.
class CryPlayer {
public:
   explicit CryPlayer(audio::Speaker &appSpeaker);

   enum class State {
      Silent,
      Loading,
      Playing,
      Failed,
   };

   // The current cry the first time, the old one the next time, and so on. After a failure, it
   // tries the same one again.
   void playNext(const std::string &pokeApiName);

   // The current cry, after a moment without changes: the Pokemon that are only passed by do not
   // make a sound.
   void playSoon(const std::string &pokeApiName);

   // Call it when the Pokemon changes: the next cry will be the current one.
   void stop();

   // Call it once per frame.
   void update();

   State state() const;

   // The last one that was asked for.
   api::CryKind kind() const;

   // Only has a value in the Failed state.
   const std::optional<api::LoadFailure> &failure() const;

private:
   struct WaitingCry {
      std::string pokeApiName;
      uint64_t startMilliseconds;
   };

   void play(const api::LoadedCry &cry);

   audio::Speaker &speaker;
   api::CryLoader loader;
   State currentState = State::Silent;
   std::optional<WaitingCry> waitingCry;
   std::optional<api::CryKind> lastKind;
   std::optional<api::LoadFailure> lastFailure;
};

} // namespace ui
