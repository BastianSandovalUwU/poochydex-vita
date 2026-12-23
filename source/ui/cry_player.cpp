#include "cry_player.h"

#include "api/pokeapi.h"

namespace ui {

namespace {

// Longer than what a button that is held down takes to repeat.
constexpr uint64_t kWaitMilliseconds = 400;

} // namespace

CryPlayer::CryPlayer(audio::Speaker &appSpeaker)
   : speaker(appSpeaker)
{
}

void CryPlayer::playNext(const std::string &pokeApiName)
{
   if (currentState == State::Loading) return;
   waitingCry.reset();
   if (currentState == State::Failed) {
      loader.retry({pokeApiName, kind()});
   } else {
      const bool isOldNext = lastKind == api::CryKind::Current && api::hasOldCry(pokeApiName);
      lastKind = isOldNext ? api::CryKind::Old : api::CryKind::Current;
      loader.request({pokeApiName, kind()});
   }
   speaker.stop();
   lastFailure.reset();
   currentState = State::Loading;
}

void CryPlayer::playSoon(const std::string &pokeApiName)
{
   stop();
   waitingCry = WaitingCry{pokeApiName, SDL_GetTicks64() + kWaitMilliseconds};
}

void CryPlayer::stop()
{
   waitingCry.reset();
   loader.cancel();
   speaker.stop();
   lastKind.reset();
   lastFailure.reset();
   currentState = State::Silent;
}

void CryPlayer::update()
{
   if (waitingCry && SDL_GetTicks64() >= waitingCry->startMilliseconds) {
      const std::string pokeApiName = waitingCry->pokeApiName;
      playNext(pokeApiName);
   }
   if (currentState == State::Playing && !speaker.isPlaying()) currentState = State::Silent;
   if (currentState != State::Loading) return;
   const std::optional<api::LoadedCry> loadedCry = loader.takeLoaded();
   if (loadedCry) play(*loadedCry);
}

void CryPlayer::play(const api::LoadedCry &cry)
{
   lastFailure = cry.failure;
   if (!lastFailure && !speaker.play(cry.samples)) {
      lastFailure = api::LoadFailure{api::FailureReason::UnexpectedResponse, SDL_GetError()};
   }
   currentState = lastFailure ? State::Failed : State::Playing;
}

CryPlayer::State CryPlayer::state() const
{
   return currentState;
}

api::CryKind CryPlayer::kind() const
{
   return lastKind.value_or(api::CryKind::Current);
}

const std::optional<api::LoadFailure> &CryPlayer::failure() const
{
   return lastFailure;
}

} // namespace ui
