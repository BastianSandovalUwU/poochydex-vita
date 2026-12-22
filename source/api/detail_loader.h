#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "api/load_failure.h"
#include "api/pokemon_detail.h"

namespace http {
class Client;
}

namespace api {

// Loads the details of the Pokemon in the background. One thread reads the ones saved on the SD
// card and another one downloads the rest from PokeAPI, so that a slow connection never delays
// what is already saved. Loaded details stay in memory, about 1 KB each.
class DetailLoader {
public:
   DetailLoader();
   ~DetailLoader();
   DetailLoader(const DetailLoader &) = delete;
   DetailLoader &operator=(const DetailLoader &) = delete;

   // Accepts the pokeApiName of each PokemonSummary. Replaces the previous request. The first ones
   // are the most urgent, and the ones that failed before are tried again.
   void request(std::vector<std::string> pokeApiNames);

   // Connects to the internet again and repeats the last request.
   void retry();

   // Returns nullptr while the detail is not ready. The pointer is valid until the loader is
   // destroyed.
   const PokemonDetail *find(const std::string &pokeApiName) const;

   // Empty unless the last attempt to load that Pokemon failed.
   std::optional<LoadFailure> failure(const std::string &pokeApiName) const;

private:
   enum class State {
      Unread,
      Unsaved,
      Ready,
      Failed,
   };

   struct Entry {
      State state = State::Unread;
      PokemonDetail detail;
      std::optional<LoadFailure> failure;
   };

   // Each thread works on the requested Pokemon that are in one state.
   void runWorker(State pendingState);
   std::optional<std::string> nextName(State state) const;
   State stateOf(const std::string &pokeApiName) const;
   void forgetFailures();

   Entry readSaved(const std::string &pokeApiName) const;
   Entry download(http::Client &client, const std::string &pokeApiName);
   bool downloadDetail(http::Client &client, const std::string &pokeApiName,
                       PokemonDetail &detail, std::optional<LoadFailure> &failure);
   bool connect();
   bool isMostUrgent(const std::string &pokeApiName) const;

   mutable std::mutex mutex;
   std::condition_variable workAvailable;
   std::vector<std::string> requestedNames;
   std::unordered_map<std::string, Entry> entries;
   bool isReconnecting = false;
   bool isStopping = false;

   std::thread reader;
   std::thread downloader;
};

} // namespace api
