#include "evolution_loader.h"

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

std::string familyCachePath(int number)
{
   return std::string(cache::kEvolutionFolder) + "/" + std::to_string(number) + ".json";
}

bool contains(const EvolutionFamily &family, int number)
{
   return std::any_of(family.begin(), family.end(), [number](const EvolutionMember &member) {
      return member.number == number;
   });
}

} // namespace

EvolutionLoader::EvolutionLoader()
   : worker(&EvolutionLoader::runWorker, this)
{
}

EvolutionLoader::~EvolutionLoader()
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      isStopping = true;
   }
   workAvailable.notify_one();
   worker.join();
}

void EvolutionLoader::request(int number)
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      requestedNumber = number;
      failures.erase(number);
   }
   workAvailable.notify_one();
}

void EvolutionLoader::retry()
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      isReconnecting = true;
      failures.erase(requestedNumber);
   }
   workAvailable.notify_one();
}

const EvolutionFamily *EvolutionLoader::find(int number) const
{
   std::lock_guard<std::mutex> lock(mutex);
   const auto family = families.find(number);
   return family == families.end() ? nullptr : &family->second;
}

std::optional<LoadFailure> EvolutionLoader::failure(int number) const
{
   std::lock_guard<std::mutex> lock(mutex);
   const auto failure = failures.find(number);
   if (failure == failures.end()) return std::nullopt;
   return failure->second;
}

void EvolutionLoader::runWorker()
{
   platform::lowerCurrentThreadPriority();
   http::Client client;

   std::unique_lock<std::mutex> lock(mutex);
   while (true) {
      workAvailable.wait(lock, [this] { return isStopping || hasWork(); });
      if (isStopping) return;

      const int number = requestedNumber;
      std::optional<LoadFailure> failure;
      lock.unlock();
      const EvolutionFamily family = load(client, number, failure);
      lock.lock();
      if (failure) failures[number] = *failure;
      // Whoever has a pointer to a family keeps it: the ones already loaded are not replaced.
      for (const EvolutionMember &member : family) families.emplace(member.number, family);
   }
}

bool EvolutionLoader::hasWork() const
{
   return requestedNumber != 0 && families.count(requestedNumber) == 0 &&
          failures.count(requestedNumber) == 0;
}

EvolutionFamily EvolutionLoader::load(http::Client &client, int number,
                                      std::optional<LoadFailure> &failure)
{
   std::string savedJson;
   if (cache::readFile(familyCachePath(number), savedJson)) {
      EvolutionFamily savedFamily = readEvolutionFamily(savedJson);
      if (contains(savedFamily, number)) return savedFamily;
   }
   return download(client, number, failure);
}

EvolutionFamily EvolutionLoader::download(http::Client &client, int number,
                                          std::optional<LoadFailure> &failure)
{
   if (!connect()) {
      failure = LoadFailure{FailureReason::NoConnection, ""};
      return {};
   }

   std::string responseBody;
   if (!fetch(client, speciesUrl(number), responseBody, failure)) return {};
   const std::string evolutionUrl = readEvolutionUrl(responseBody);
   if (!evolutionUrl.empty() && !fetch(client, evolutionUrl, responseBody, failure)) return {};
   EvolutionFamily family = readEvolutionFamily(responseBody);
   if (!contains(family, number)) {
      failure = LoadFailure{FailureReason::UnexpectedResponse, ""};
      return {};
   }
   // Saved as it is, so that the app can start using more of it without downloading it again.
   for (const EvolutionMember &member : family) {
      cache::writeFile(familyCachePath(member.number), responseBody);
   }
   return family;
}

// Connecting can take several seconds, so it is only tried again when the user asks for it.
bool EvolutionLoader::connect()
{
   bool shouldReconnect;
   {
      std::lock_guard<std::mutex> lock(mutex);
      shouldReconnect = std::exchange(isReconnecting, false);
   }
   return shouldReconnect ? network::connect() : network::waitForConnection();
}

} // namespace api
