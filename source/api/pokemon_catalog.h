#pragma once

#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "api/load_failure.h"
#include "api/poochydex_api.h"

namespace http {
class Client;
}

namespace api {

enum class CatalogStatus {
   Loading,
   UpToDate,
   Failed,
};

// Loads all the Pokemon, and then their alternate forms, on a worker thread: first the copies
// saved on the SD card, so they show up right away, and then the current ones from the API.
class PokemonCatalog {
public:
   PokemonCatalog() = default;
   ~PokemonCatalog();
   PokemonCatalog(const PokemonCatalog &) = delete;
   PokemonCatalog &operator=(const PokemonCatalog &) = delete;

   // Call it again to retry after a failure. Does nothing while a load is still running.
   void startLoading();

   CatalogStatus status() const;

   // Only has a meaning while the status is Failed.
   LoadFailure failure() const;

   // Returns false, leaving the list untouched, when nothing new arrived since the last call. The
   // list is sorted by number, with the forms after their species.
   bool takeNewList(std::vector<PokemonSummary> &pokemonList);

private:
   void load();
   void readSavedCopies();
   std::optional<LoadFailure> updateSpecies(http::Client &client);
   std::optional<LoadFailure> updateForms(http::Client &client);
   void publishList();
   void finishLoading(const std::optional<LoadFailure> &failure);

   std::thread worker;

   // Only used by the worker.
   std::string speciesJson;
   std::string formsJson;
   std::vector<PokemonSummary> speciesList;

   // Shared with the worker and protected by the mutex.
   mutable std::mutex mutex;
   CatalogStatus currentStatus = CatalogStatus::Failed;
   LoadFailure currentFailure;
   std::vector<PokemonSummary> newList;
};

} // namespace api
