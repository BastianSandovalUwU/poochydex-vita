#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>

#include "api/evolution_family.h"
#include "api/load_failure.h"

namespace http {
class Client;
}

namespace api {

// Loads the evolution families in the background, from the SD card or from PokeAPI. They are known
// by the number of any of their members.
class EvolutionLoader {
public:
   EvolutionLoader();
   ~EvolutionLoader();
   EvolutionLoader(const EvolutionLoader &) = delete;
   EvolutionLoader &operator=(const EvolutionLoader &) = delete;

   // Replaces the previous request. If it failed before, it is tried again.
   void request(int number);

   // Connects to the internet again and repeats the last request.
   void retry();

   // Returns nullptr while the family is not ready. The pointer is valid until the loader is
   // destroyed.
   const EvolutionFamily *find(int number) const;

   // Empty unless the last attempt to load that family failed.
   std::optional<LoadFailure> failure(int number) const;

private:
   void runWorker();
   bool hasWork() const;
   EvolutionFamily load(http::Client &client, int number, std::optional<LoadFailure> &failure);
   EvolutionFamily download(http::Client &client, int number,
                            std::optional<LoadFailure> &failure);
   bool connect();

   mutable std::mutex mutex;
   std::condition_variable workAvailable;
   int requestedNumber = 0;
   std::unordered_map<int, EvolutionFamily> families;
   std::unordered_map<int, LoadFailure> failures;
   bool isReconnecting = false;
   bool isStopping = false;

   std::thread worker;
};

} // namespace api
