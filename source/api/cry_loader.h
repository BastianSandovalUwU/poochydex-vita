#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>

#include "api/cry.h"
#include "api/load_failure.h"
#include "audio/sound_decoder.h"

namespace http {
class Client;
}

namespace api {

struct LoadedCry {
   audio::Samples samples;
   // Empty unless it could not be loaded.
   std::optional<LoadFailure> failure;
};

// Loads one cry at a time in the background, from the SD card or from PokeAPI.
class CryLoader {
public:
   CryLoader();
   ~CryLoader();
   CryLoader(const CryLoader &) = delete;
   CryLoader &operator=(const CryLoader &) = delete;

   // Replaces the previous request.
   void request(const Cry &cry);

   // The same, but connects to the internet again if it is needed.
   void retry(const Cry &cry);

   void cancel();

   // Has a value only once for each request, when it finishes.
   std::optional<LoadedCry> takeLoaded();

private:
   struct Request {
      Cry cry;
      bool shouldReconnect = false;
   };

   void replaceRequest(std::optional<Request> newRequest);
   void runWorker();

   std::mutex mutex;
   std::condition_variable workAvailable;
   std::optional<Request> pendingRequest;
   std::optional<LoadedCry> loadedCry;
   // Tells the current request from the ones that finish too late.
   unsigned int requestCount = 0;
   bool isStopping = false;

   std::thread worker;
};

} // namespace api
