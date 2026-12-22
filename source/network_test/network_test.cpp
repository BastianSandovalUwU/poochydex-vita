#include "network_test.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <iterator>
#include <mutex>
#include <thread>
#include <vector>

#include <SDL_image.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>

#include "api/json.h"
#include "net/host_addresses.h"
#include "net/http.h"
#include "net/network.h"
#include "platform/worker_thread.h"

namespace network_test {

std::atomic<int> longestFrameMilliseconds{0};

namespace {

constexpr const char *kUrlStart = "https://";
constexpr const char *kListUrl = "https://poochy-dex-api-node-js.vercel.app/api/pokemon";
constexpr const char *kFormsUrl = "https://poochy-dex-api-node-js.vercel.app/api/pokemon-forms";
constexpr const char *kSpeciesUrl = "https://pokeapi.co/api/v2/pokemon-species/";
constexpr const char *kShinyModelUrl = "https://raw.githubusercontent.com/PokeAPI/sprites/master/"
                                       "sprites/pokemon/other/home/shiny/";
constexpr const char *kHosts[] = {"poochy-dex-api-node-js.vercel.app", "pokeapi.co",
                                  "i.imgur.com", "raw.githubusercontent.com"};

constexpr int kWorkerCount = 4;
constexpr int kRoundCount = 12;
constexpr int kIconsPerRound = 5;
// A new client has to open its connections again.
constexpr int kRequestsPerClient = 6;
constexpr int kBytesPerKilobyte = 1024;

enum class Content {
   Json,
   Picture,
};

struct Request {
   std::string url;
   Content content;
};

struct Totals {
   std::atomic<int> nextRequest{0};
   std::atomic<int> successCount{0};
   std::atomic<int> byteCount{0};
   std::atomic<int> smallestFreeStack{0};
};

using Clock = std::chrono::steady_clock;

int millisecondsSince(Clock::time_point startTime)
{
   const auto elapsedTime = Clock::now() - startTime;
   return (int)std::chrono::duration_cast<std::chrono::milliseconds>(elapsedTime).count();
}

std::string hostOf(const std::string &url)
{
   const size_t hostStart = std::strlen(kUrlStart);
   return url.substr(hostStart, url.find('/', hostStart) - hostStart);
}

// The same work as the app: the decoded picture ends in the format of the GPU.
bool isValidPicture(const std::string &body)
{
   SDL_Surface *picture = IMG_Load_RW(SDL_RWFromConstMem(body.data(), (int)body.size()), 1);
   SDL_Surface *converted =
      picture ? SDL_ConvertSurfaceFormat(picture, SDL_PIXELFORMAT_RGBA32, 0) : nullptr;
   const bool isValid = converted != nullptr;
   SDL_FreeSurface(converted);
   SDL_FreeSurface(picture);
   return isValid;
}

bool isValid(const std::string &body, Content content)
{
   return content == Content::Picture ? isValidPicture(body) : json::parse(body) != nullptr;
}

// Returns an empty text when everything went well.
std::string failureOf(const http::Response &response, Content content)
{
   if (!response.isSuccessful()) return response.errorMessage;
   return isValid(response.body, content) ? "" : "Unexpected content";
}

std::vector<std::string> readIconUrls(const std::string &listBody)
{
   std::vector<std::string> iconUrls;
   const json::ValuePointer root = json::parse(listBody);
   size_t pokemonIndex;
   json_t *pokemon;
   json_array_foreach(json_object_get(root.get(), "data"), pokemonIndex, pokemon) {
      const std::string url = json::readString(json_object_get(pokemon, "sprites"), "iconUrl");
      if (!url.empty()) iconUrls.push_back(url);
   }
   return iconUrls;
}

// Returns the addresses of the icons that the list has.
std::vector<std::string> testEachHost(http::CertificateSource source, const AddLine &addLine)
{
   std::vector<std::string> iconUrls;
   http::Client client(source);
   std::vector<Request> requests = {{kListUrl, Content::Json},
                                    {kFormsUrl, Content::Json},
                                    {std::string(kSpeciesUrl) + "1/", Content::Json},
                                    {std::string(kShinyModelUrl) + "494.png", Content::Picture}};
   for (size_t requestIndex = 0; requestIndex < requests.size(); ++requestIndex) {
      const Request request = requests[requestIndex];
      const Clock::time_point startTime = Clock::now();
      const http::Response response = client.get(request.url);
      const int totalMilliseconds = millisecondsSince(startTime);
      const http::ConnectionTime connection = client.lastConnectionTime();
      const Clock::time_point readTime = Clock::now();
      const std::string failure = failureOf(response, request.content);
      const std::string size = std::to_string(response.body.size() / kBytesPerKilobyte) + " KB";
      addLine((failure.empty() ? "OK  " : "FAILED " + failure + "  ") + hostOf(request.url) +
              "  " + size + "  " + std::to_string(totalMilliseconds) + " ms (TCP " +
              std::to_string(connection.tcpMilliseconds) + ", TLS " +
              std::to_string(connection.tlsMilliseconds) + "), read in " +
              std::to_string(millisecondsSince(readTime)) + " ms");
      if (request.url == kListUrl) {
         iconUrls = readIconUrls(response.body);
         if (!iconUrls.empty()) requests.push_back({iconUrls.front(), Content::Picture});
      }
   }
   return iconUrls;
}

std::vector<Request> mixRequests(const std::vector<std::string> &iconUrls)
{
   std::vector<Request> requests;
   for (int round = 0; round < kRoundCount; ++round) {
      const std::string number = std::to_string(round + 1);
      requests.push_back({kSpeciesUrl + number + "/", Content::Json});
      requests.push_back({kFormsUrl, Content::Json});
      requests.push_back({kShinyModelUrl + number + ".png", Content::Picture});
      for (int icon = 0; icon < kIconsPerRound; ++icon) {
         const size_t iconIndex = round * kIconsPerRound + icon;
         if (iconIndex < iconUrls.size()) {
            requests.push_back({iconUrls[iconIndex], Content::Picture});
         }
      }
   }
   return requests;
}

void runWorker(const std::vector<Request> &requests, Totals &totals, const AddLine &addLine)
{
   platform::lowerCurrentThreadPriority();
   bool hasRequests = true;
   while (hasRequests) {
      http::Client client;
      for (int useCount = 0; useCount < kRequestsPerClient; ++useCount) {
         const size_t requestIndex = totals.nextRequest++;
         hasRequests = requestIndex < requests.size();
         if (!hasRequests) break;

         const Request &request = requests[requestIndex];
         // Makes the threads look for different hosts at the same time.
         host_addresses::forget(kHosts[requestIndex % std::size(kHosts)]);
         const http::Response response = client.get(request.url);
         const std::string failure = failureOf(response, request.content);
         totals.byteCount += response.body.size();
         if (failure.empty()) {
            ++totals.successCount;
         } else {
            addLine("FAILED " + failure + "  " + request.url);
         }
      }
   }
   const int freeStack = sceKernelGetThreadStackFreeSize(sceKernelGetThreadId());
   int smallestFreeStack = totals.smallestFreeStack;
   while (freeStack < smallestFreeStack &&
          !totals.smallestFreeStack.compare_exchange_weak(smallestFreeStack, freeStack)) {}
}

void testSeveralThreads(const std::vector<std::string> &iconUrls, const AddLine &addLine)
{
   const std::vector<Request> requests = mixRequests(iconUrls);
   Totals totals;
   totals.smallestFreeStack = INT32_MAX;
   longestFrameMilliseconds = 0;
   const Clock::time_point startTime = Clock::now();

   std::vector<std::thread> workers;
   for (int workerIndex = 0; workerIndex < kWorkerCount; ++workerIndex) {
      workers.emplace_back([&] { runWorker(requests, totals, addLine); });
   }
   for (std::thread &worker : workers) worker.join();

   addLine(std::to_string(kWorkerCount) + " threads: " + std::to_string(totals.successCount) +
           " of " + std::to_string(requests.size()) + " OK  " +
           std::to_string(totals.byteCount / kBytesPerKilobyte) + " KB  " +
           std::to_string(millisecondsSince(startTime)) + " ms  longest frame " +
           std::to_string(longestFrameMilliseconds) + " ms  free stack " +
           std::to_string(totals.smallestFreeStack) + " bytes");
}

} // namespace

void run(const AddLine &addLine)
{
   addLine("");
   addLine("CPU at " + std::to_string(scePowerGetArmClockFrequency()) + " MHz");
   const Clock::time_point startTime = Clock::now();
   const bool isConnected = network::connect();
   addLine(std::string(isConnected ? "Connected" : "Not connected") + "  " +
           std::to_string(millisecondsSince(startTime)) + " ms");

   addLine("Certificates from memory:");
   testEachHost(http::CertificateSource::Memory, addLine);
   addLine("Certificates from a file:");
   const std::vector<std::string> iconUrls =
      testEachHost(http::CertificateSource::File, addLine);
   testSeveralThreads(iconUrls, addLine);
   addLine("Finished.  ✕ Repeat   △ Repeat at 444 MHz   PS Exit");
}

} // namespace network_test
