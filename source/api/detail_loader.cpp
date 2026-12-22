#include "detail_loader.h"

#include <algorithm>
#include <utility>

#include "api/fetch.h"
#include "api/pokeapi.h"
#include "cache/sd_cache.h"
#include "net/http.h"
#include "net/network.h"
#include "platform/worker_thread.h"

namespace api {

namespace {

constexpr size_t kMinimumDigits = 4;

// "25" -> "pokemon/0025.json"
std::string detailCachePath(const std::string &pokeApiName)
{
   const size_t missingDigits = kMinimumDigits - std::min(pokeApiName.size(), kMinimumDigits);
   return std::string(cache::kPokemonFolder) + "/" + std::string(missingDigits, '0') +
          pokeApiName + ".json";
}

std::string abilityCachePath(const std::string &identifier)
{
   return std::string(cache::kAbilityFolder) + "/" + identifier + ".json";
}

// Many Pokemon share the same abilities, so their names are saved on their own.
bool loadAbilityName(http::Client &client, PokemonAbility &ability,
                     std::optional<LoadFailure> &failure)
{
   const std::string cachePath = abilityCachePath(ability.identifier);
   std::string savedJson;
   if (cache::readFile(cachePath, savedJson)) {
      const std::optional<LocalizedText> savedName = parseSavedText(savedJson);
      if (savedName) {
         ability.name = *savedName;
         return true;
      }
   }

   std::string responseBody;
   if (!fetch(client, abilityUrl(ability.identifier), responseBody, failure)) return false;
   if (!readAbilityName(responseBody, ability.name)) {
      failure = LoadFailure{FailureReason::UnexpectedResponse, ""};
      return false;
   }
   cache::writeFile(cachePath, serializeText(ability.name));
   return true;
}

} // namespace

DetailLoader::DetailLoader()
   : reader(&DetailLoader::runWorker, this, State::Unread),
     downloader(&DetailLoader::runWorker, this, State::Unsaved)
{
}

DetailLoader::~DetailLoader()
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      isStopping = true;
   }
   workAvailable.notify_all();
   reader.join();
   downloader.join();
}

void DetailLoader::request(std::vector<std::string> pokeApiNames)
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      requestedNames = std::move(pokeApiNames);
      forgetFailures();
   }
   workAvailable.notify_all();
}

void DetailLoader::retry()
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      isReconnecting = true;
      forgetFailures();
   }
   workAvailable.notify_all();
}

const PokemonDetail *DetailLoader::find(const std::string &pokeApiName) const
{
   std::lock_guard<std::mutex> lock(mutex);
   return stateOf(pokeApiName) == State::Ready ? &entries.at(pokeApiName).detail : nullptr;
}

std::optional<LoadFailure> DetailLoader::failure(const std::string &pokeApiName) const
{
   std::lock_guard<std::mutex> lock(mutex);
   if (stateOf(pokeApiName) != State::Failed) return std::nullopt;
   return entries.at(pokeApiName).failure;
}

void DetailLoader::runWorker(State pendingState)
{
   platform::lowerCurrentThreadPriority();
   http::Client client;

   std::unique_lock<std::mutex> lock(mutex);
   while (true) {
      workAvailable.wait(lock, [&] { return isStopping || nextName(pendingState); });
      if (isStopping) return;

      const std::string pokeApiName = *nextName(pendingState);
      lock.unlock();
      Entry entry =
         pendingState == State::Unread ? readSaved(pokeApiName) : download(client, pokeApiName);
      lock.lock();
      entries[pokeApiName] = std::move(entry);
      workAvailable.notify_all();
   }
}

std::optional<std::string> DetailLoader::nextName(State state) const
{
   for (const std::string &pokeApiName : requestedNames) {
      if (stateOf(pokeApiName) == state) return pokeApiName;
   }
   return std::nullopt;
}

DetailLoader::State DetailLoader::stateOf(const std::string &pokeApiName) const
{
   const auto entry = entries.find(pokeApiName);
   return entry == entries.end() ? State::Unread : entry->second.state;
}

void DetailLoader::forgetFailures()
{
   for (const std::string &pokeApiName : requestedNames) {
      if (stateOf(pokeApiName) == State::Failed) entries.at(pokeApiName).state = State::Unsaved;
   }
}

DetailLoader::Entry DetailLoader::readSaved(const std::string &pokeApiName) const
{
   std::string savedJson;
   if (!cache::readFile(detailCachePath(pokeApiName), savedJson)) return {State::Unsaved, {}, {}};
   std::optional<PokemonDetail> detail = parseSavedDetail(savedJson);
   if (!detail) return {State::Unsaved, {}, {}};
   return {State::Ready, std::move(*detail), {}};
}

DetailLoader::Entry DetailLoader::download(http::Client &client, const std::string &pokeApiName)
{
   Entry entry;
   if (downloadDetail(client, pokeApiName, entry.detail, entry.failure)) {
      cache::writeFile(detailCachePath(pokeApiName), serializeDetail(entry.detail));
      entry.state = State::Ready;
   } else {
      entry.state = entry.failure ? State::Failed : State::Unsaved;
   }
   return entry;
}

// When it returns false without a failure, it stopped because another Pokemon is more urgent.
bool DetailLoader::downloadDetail(http::Client &client, const std::string &pokeApiName,
                                  PokemonDetail &detail, std::optional<LoadFailure> &failure)
{
   if (!connect()) {
      failure = LoadFailure{FailureReason::NoConnection, ""};
      return false;
   }

   std::string responseBody;
   std::string speciesUrl;
   if (!isMostUrgent(pokeApiName)) return false;
   if (!fetch(client, pokemonUrl(pokeApiName), responseBody, failure)) return false;
   if (!readPokemon(std::move(responseBody), detail, speciesUrl)) {
      failure = LoadFailure{FailureReason::UnexpectedResponse, ""};
      return false;
   }
   if (!isMostUrgent(pokeApiName)) return false;
   if (!fetch(client, speciesUrl, responseBody, failure)) return false;
   if (!readSpecies(responseBody, detail)) {
      failure = LoadFailure{FailureReason::UnexpectedResponse, ""};
      return false;
   }
   for (PokemonAbility &ability : detail.abilities) {
      if (!isMostUrgent(pokeApiName)) return false;
      if (!loadAbilityName(client, ability, failure)) return false;
   }
   return true;
}

// Connecting can take several seconds, so it is only tried again when the user asks for it.
bool DetailLoader::connect()
{
   bool shouldReconnect;
   {
      std::lock_guard<std::mutex> lock(mutex);
      shouldReconnect = std::exchange(isReconnecting, false);
   }
   return shouldReconnect ? network::connect() : network::waitForConnection();
}

bool DetailLoader::isMostUrgent(const std::string &pokeApiName) const
{
   std::lock_guard<std::mutex> lock(mutex);
   return nextName(State::Unsaved) == pokeApiName;
}

} // namespace api
