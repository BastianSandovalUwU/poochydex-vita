#include "pokemon_catalog.h"

#include <algorithm>
#include <iterator>

#include "cache/sd_cache.h"
#include "net/http.h"
#include "net/network.h"
#include "platform/worker_thread.h"

namespace api {

namespace {

constexpr const char *kListCachePath = "pokemon_list.json";
constexpr const char *kFormsCachePath = "pokemon_forms.json";

} // namespace

PokemonCatalog::~PokemonCatalog()
{
   if (worker.joinable()) worker.join();
}

void PokemonCatalog::startLoading()
{
   if (status() == CatalogStatus::Loading) return;
   if (worker.joinable()) worker.join();

   currentStatus = CatalogStatus::Loading;
   worker = std::thread(&PokemonCatalog::load, this);
}

CatalogStatus PokemonCatalog::status() const
{
   std::lock_guard<std::mutex> lock(mutex);
   return currentStatus;
}

LoadFailure PokemonCatalog::failure() const
{
   std::lock_guard<std::mutex> lock(mutex);
   return currentFailure;
}

bool PokemonCatalog::takeNewList(std::vector<PokemonSummary> &pokemonList)
{
   std::lock_guard<std::mutex> lock(mutex);
   if (newList.empty()) return false;

   pokemonList = std::move(newList);
   newList.clear();
   return true;
}

void PokemonCatalog::load()
{
   platform::lowerCurrentThreadPriority();
   if (speciesList.empty()) readSavedCopies();

   if (!network::connect()) {
      finishLoading(LoadFailure{FailureReason::NoConnection, ""});
      return;
   }

   http::Client client;
   std::optional<LoadFailure> failure = updateSpecies(client);
   if (!failure) failure = updateForms(client);
   finishLoading(failure);
}

void PokemonCatalog::readSavedCopies()
{
   if (!cache::readFile(kListCachePath, speciesJson)) return;
   speciesList = parsePokemonList(speciesJson);
   cache::readFile(kFormsCachePath, formsJson);
   publishList();
}

std::optional<LoadFailure> PokemonCatalog::updateSpecies(http::Client &client)
{
   http::Response response = client.get(kPokemonListUrl);
   if (!response.isSuccessful()) {
      return LoadFailure{FailureReason::RequestFailed, response.errorMessage};
   }
   if (response.body == speciesJson) return std::nullopt;

   std::vector<PokemonSummary> newSpecies = parsePokemonList(response.body);
   if (newSpecies.empty()) return LoadFailure{FailureReason::UnexpectedResponse, ""};

   speciesList = std::move(newSpecies);
   speciesJson = std::move(response.body);
   publishList();
   cache::writeFile(kListCachePath, speciesJson);
   return std::nullopt;
}

std::optional<LoadFailure> PokemonCatalog::updateForms(http::Client &client)
{
   http::Response response = client.get(kPokemonFormsUrl);
   if (!response.isSuccessful()) {
      return LoadFailure{FailureReason::RequestFailed, response.errorMessage};
   }
   if (response.body == formsJson) return std::nullopt;
   if (parsePokemonForms(response.body, speciesList).empty()) {
      return LoadFailure{FailureReason::UnexpectedResponse, ""};
   }

   formsJson = std::move(response.body);
   publishList();
   cache::writeFile(kFormsCachePath, formsJson);
   return std::nullopt;
}

void PokemonCatalog::publishList()
{
   std::vector<PokemonSummary> pokemonList = speciesList;
   std::vector<PokemonSummary> forms = parsePokemonForms(formsJson, speciesList);
   std::vector<PokemonSummary> missingForms = makeMissingForms(forms, speciesList);
   std::move(forms.begin(), forms.end(), std::back_inserter(pokemonList));
   std::move(missingForms.begin(), missingForms.end(), std::back_inserter(pokemonList));
   std::stable_sort(pokemonList.begin(), pokemonList.end(),
                    [](const PokemonSummary &first, const PokemonSummary &second) {
                       return first.number < second.number;
                    });

   std::lock_guard<std::mutex> lock(mutex);
   newList = std::move(pokemonList);
}

void PokemonCatalog::finishLoading(const std::optional<LoadFailure> &failure)
{
   std::lock_guard<std::mutex> lock(mutex);
   currentStatus = failure ? CatalogStatus::Failed : CatalogStatus::UpToDate;
   currentFailure = failure.value_or(LoadFailure{});
}

} // namespace api
