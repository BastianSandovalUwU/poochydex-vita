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
   : reader(&DetailLoader::runWorker, this, Source::SdCard),
     downloader(&DetailLoader::runWorker, this, Source::PokeApi)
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
   const auto entry = entries.find(pokeApiName);
   return entry == entries.end() ? nullptr : entry->second.detail.get();
}

std::optional<LoadFailure> DetailLoader::failure(const std::string &pokeApiName) const
{
   std::lock_guard<std::mutex> lock(mutex);
   if (stateOf(pokeApiName) != State::Failed) return std::nullopt;
   return entries.at(pokeApiName).failure;
}

void DetailLoader::runWorker(Source source)
{
   platform::lowerCurrentThreadPriority();
   http::Client client;

   std::unique_lock<std::mutex> lock(mutex);
   while (true) {
      workAvailable.wait(lock, [&] { return isStopping || nextName(source); });
      if (isStopping) return;

      const std::string pokeApiName = *nextName(source);
      lock.unlock();
      if (source == Source::SdCard) {
         readSaved(pokeApiName);
      } else {
         download(client, pokeApiName);
      }
      lock.lock();
      workAvailable.notify_all();
   }
}

bool DetailLoader::isPending(State state, Source source)
{
   if (source == Source::SdCard) return state == State::Unread;
   return state == State::Unsaved || state == State::Incomplete;
}

std::optional<std::string> DetailLoader::nextName(Source source) const
{
   for (const std::string &pokeApiName : requestedNames) {
      if (isPending(stateOf(pokeApiName), source)) return pokeApiName;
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
      const auto entry = entries.find(pokeApiName);
      if (entry == entries.end()) continue;
      State &state = entry->second.state;
      if (state == State::Failed) state = State::Unsaved;
      const bool isReady = state == State::Ready;
      if (isReady && !entry->second.detail->hasAllEntries) state = State::Incomplete;
   }
}

void DetailLoader::readSaved(const std::string &pokeApiName)
{
   std::string savedJson;
   std::optional<PokemonDetail> detail;
   if (cache::readFile(detailCachePath(pokeApiName), savedJson)) {
      detail = parseSavedDetail(savedJson);
   }

   std::lock_guard<std::mutex> lock(mutex);
   Entry &entry = entries[pokeApiName];
   entry.state = State::Unsaved;
   if (!detail) return;
   entry.state = detail->hasAllEntries ? State::Ready : State::Incomplete;
   entry.detail = std::make_unique<const PokemonDetail>(std::move(*detail));
}

void DetailLoader::download(http::Client &client, const std::string &pokeApiName)
{
   PokemonDetail detail;
   std::optional<LoadFailure> failure;
   const bool isDownloaded = downloadDetail(client, pokeApiName, detail, failure);
   if (isDownloaded) cache::writeFile(detailCachePath(pokeApiName), serializeDetail(detail));

   std::lock_guard<std::mutex> lock(mutex);
   Entry &entry = entries[pokeApiName];
   if (isDownloaded) {
      entry.state = State::Ready;
      entry.replacedDetail = std::move(entry.detail);
      entry.detail = std::make_unique<const PokemonDetail>(std::move(detail));
   } else if (failure) {
      // The incomplete one is enough until the Pokemon is requested again.
      entry.state = entry.detail ? State::Ready : State::Failed;
      entry.failure = failure;
   }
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
   return nextName(Source::PokeApi) == pokeApiName;
}

} // namespace api
