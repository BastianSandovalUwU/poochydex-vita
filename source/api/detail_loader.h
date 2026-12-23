#pragma once

#include <condition_variable>
#include <memory>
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
// what is already saved. Loaded details stay in memory, about 4 KB each.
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
      // It can be shown, but PokeAPI has more.
      Incomplete,
      Ready,
      Failed,
   };

   struct Entry {
      State state = State::Unread;
      std::unique_ptr<const PokemonDetail> detail;
      // The incomplete one stays in memory, because its pointer can still be in use.
      std::unique_ptr<const PokemonDetail> replacedDetail;
      std::optional<LoadFailure> failure;
   };

   enum class Source {
      SdCard,
      PokeApi,
   };

   // Each thread loads the requested Pokemon from one source.
   void runWorker(Source source);
   static bool isPending(State state, Source source);
   std::optional<std::string> nextName(Source source) const;
   State stateOf(const std::string &pokeApiName) const;
   void forgetFailures();

   void readSaved(const std::string &pokeApiName);
   void download(http::Client &client, const std::string &pokeApiName);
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
