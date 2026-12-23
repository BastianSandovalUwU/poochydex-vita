#include "cry_loader.h"

#include <utility>

#include "api/fetch.h"
#include "api/pokeapi.h"
#include "cache/sd_cache.h"
#include "net/http.h"
#include "net/network.h"
#include "platform/worker_thread.h"

namespace api {

namespace {

std::string cryCachePath(const Cry &cry)
{
   const char *suffix = cry.kind == CryKind::Old ? "-old" : "";
   return std::string(cache::kCryFolder) + "/" + cry.pokeApiName + suffix;
}

LoadedCry failedCry(FailureReason reason)
{
   return {{}, LoadFailure{reason, ""}};
}

LoadedCry download(http::Client &client, const Cry &cry, bool shouldReconnect)
{
   // Connecting can take several seconds, so it is only tried again when the user asks for it.
   const bool isConnected = shouldReconnect ? network::connect() : network::waitForConnection();
   if (!isConnected) return failedCry(FailureReason::NoConnection);

   std::string file;
   LoadedCry loadedCry;
   if (!fetch(client, cryUrl(cry), file, loadedCry.failure)) return loadedCry;
   loadedCry.samples = audio::decodeSound(file);
   if (loadedCry.samples.empty()) return failedCry(FailureReason::UnexpectedResponse);
   cache::writeFile(cryCachePath(cry), file);
   return loadedCry;
}

LoadedCry load(http::Client &client, const Cry &cry, bool shouldReconnect)
{
   std::string savedFile;
   if (cache::readFile(cryCachePath(cry), savedFile)) {
      audio::Samples samples = audio::decodeSound(savedFile);
      if (!samples.empty()) return {std::move(samples), std::nullopt};
   }
   return download(client, cry, shouldReconnect);
}

} // namespace

CryLoader::CryLoader()
   : worker(&CryLoader::runWorker, this)
{
}

CryLoader::~CryLoader()
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      isStopping = true;
   }
   workAvailable.notify_one();
   worker.join();
}

void CryLoader::request(const Cry &cry)
{
   replaceRequest(Request{cry, false});
}

void CryLoader::retry(const Cry &cry)
{
   replaceRequest(Request{cry, true});
}

void CryLoader::cancel()
{
   replaceRequest(std::nullopt);
}

void CryLoader::replaceRequest(std::optional<Request> newRequest)
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      pendingRequest = std::move(newRequest);
      loadedCry.reset();
      ++requestCount;
   }
   workAvailable.notify_one();
}

std::optional<LoadedCry> CryLoader::takeLoaded()
{
   std::lock_guard<std::mutex> lock(mutex);
   return std::exchange(loadedCry, std::nullopt);
}

void CryLoader::runWorker()
{
   platform::lowerCurrentThreadPriority();
   http::Client client;

   std::unique_lock<std::mutex> lock(mutex);
   while (true) {
      workAvailable.wait(lock, [this] { return isStopping || pendingRequest; });
      if (isStopping) return;

      const Request request = *std::exchange(pendingRequest, std::nullopt);
      const unsigned int requestNumber = requestCount;
      lock.unlock();
      LoadedCry newCry = load(client, request.cry, request.shouldReconnect);
      lock.lock();
      if (requestNumber == requestCount) loadedCry = std::move(newCry);
   }
}

} // namespace api
