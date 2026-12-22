#include "texture_loader.h"

#include <algorithm>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <unordered_set>

#include <SDL_image.h>

#include "cache/sd_cache.h"
#include "net/http.h"
#include "net/network.h"
#include "platform/worker_thread.h"

namespace gfx {

namespace {

// Four icons of the list. The models are bigger, so there is only one per frame.
constexpr size_t kUploadBytesPerFrame = 256 * 1024;
constexpr size_t kTextureMemoryLimitBytes = 32 * 1024 * 1024;
constexpr uint64_t kFirstRetryMilliseconds = 1000;
constexpr int kMaximumRetryDoublings = 6;
constexpr const char *kSchemeEnd = "://";

size_t byteCountOf(const SDL_Surface *surface)
{
   return surface ? (size_t)surface->pitch * surface->h : 0;
}

// Has the whole path of the URL, because PokeAPI repeats the file names in every folder.
std::string cachePathFor(const std::string &url)
{
   const size_t hostStart = url.find(kSchemeEnd) + std::strlen(kSchemeEnd);
   std::string fileName = url.substr(url.find('/', hostStart) + 1);
   std::replace(fileName.begin(), fileName.end(), '/', '-');
   return std::string(cache::kImageFolder) + "/" + fileName;
}

SurfacePointer decodeImage(const std::string &imageData)
{
   SDL_RWops *stream = SDL_RWFromConstMem(imageData.data(), (int)imageData.size());
   const SurfacePointer image(IMG_Load_RW(stream, 1));
   if (!image) return nullptr;
   // The GPU format, so that the main thread does not have to convert the pixels.
   return SurfacePointer(SDL_ConvertSurfaceFormat(image.get(), SDL_PIXELFORMAT_RGBA32, 0));
}

// Each screen has its own loader. When both need the same image, the second one waits here until
// it is on the SD card.
class ImageTurn {
public:
   explicit ImageTurn(const std::string &imageUrl)
      : url(imageUrl)
   {
      std::unique_lock<std::mutex> lock(mutex);
      turnEnded.wait(lock, [this] { return busyUrls.count(url) == 0; });
      busyUrls.insert(url);
   }

   ~ImageTurn()
   {
      {
         std::lock_guard<std::mutex> lock(mutex);
         busyUrls.erase(url);
      }
      turnEnded.notify_all();
   }

   ImageTurn(const ImageTurn &) = delete;
   ImageTurn &operator=(const ImageTurn &) = delete;

private:
   inline static std::mutex mutex;
   inline static std::condition_variable turnEnded;
   inline static std::unordered_set<std::string> busyUrls;

   const std::string url;
};

SurfacePointer loadImage(http::Client &client, const std::string &url)
{
   const ImageTurn turn(url);
   const std::string cachePath = cachePathFor(url);
   std::string cachedData;
   if (cache::readFile(cachePath, cachedData)) {
      // A copy cut short by a power-off does not decode, and is downloaded again.
      SurfacePointer cachedImage = decodeImage(cachedData);
      if (cachedImage) return cachedImage;
   }

   if (!network::isConnected()) return nullptr;
   const http::Response response = client.get(url);
   if (!response.isSuccessful()) return nullptr;

   SurfacePointer downloadedImage = decodeImage(response.body);
   if (downloadedImage) cache::writeFile(cachePath, response.body);
   return downloadedImage;
}

} // namespace

TextureLoader::TextureLoader(Renderer &targetRenderer, int workerCount)
   : renderer(targetRenderer)
{
   for (int workerIndex = 0; workerIndex < workerCount; ++workerIndex) {
      workers.emplace_back(&TextureLoader::runWorker, this);
   }
}

TextureLoader::~TextureLoader()
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      isStopping = true;
   }
   workAvailable.notify_all();
   for (std::thread &worker : workers) worker.join();
}

SDL_Texture *TextureLoader::find(const std::string &url)
{
   if (url.empty()) return nullptr;

   auto entry = textures.find(url);
   if (entry == textures.end()) {
      missingUrls.push_back(url);
      return nullptr;
   }
   entry->second.lastUsedFrame = currentFrame;
   return entry->second.texture.get();
}

bool TextureLoader::hasFailed(const std::string &url) const
{
   return failures.count(url) > 0;
}

void TextureLoader::update()
{
   uploadDecodedImages();
   queueMissingImages();
   discardOldTextures();
   ++currentFrame;
}

void TextureLoader::runWorker()
{
   platform::lowerCurrentThreadPriority();
   http::Client client;

   std::unique_lock<std::mutex> lock(mutex);
   while (true) {
      workAvailable.wait(lock, [this] { return isStopping || !queuedUrls.empty(); });
      if (isStopping) return;

      const std::string url = std::move(queuedUrls.front());
      queuedUrls.pop_front();
      activeUrls.insert(url);

      lock.unlock();
      SurfacePointer surface = loadImage(client, url);
      lock.lock();
      decodedImages.push_back({url, std::move(surface)});
   }
}

void TextureLoader::uploadDecodedImages()
{
   std::vector<DecodedImage> images;
   size_t takenByteCount = 0;
   {
      std::lock_guard<std::mutex> lock(mutex);
      while (!decodedImages.empty() && takenByteCount < kUploadBytesPerFrame) {
         takenByteCount += byteCountOf(decodedImages.front().surface.get());
         activeUrls.erase(decodedImages.front().url);
         images.push_back(std::move(decodedImages.front()));
         decodedImages.pop_front();
      }
   }

   for (const DecodedImage &image : images) {
      if (!image.surface) {
         rememberFailure(image.url);
         continue;
      }
      LoadedTexture loadedTexture;
      loadedTexture.texture = renderer.createTexture(image.surface.get());
      loadedTexture.byteCount = byteCountOf(image.surface.get());
      loadedTexture.lastUsedFrame = currentFrame;
      textureByteCount += loadedTexture.byteCount;
      textures[image.url] = std::move(loadedTexture);
      failures.erase(image.url);
   }
}

void TextureLoader::queueMissingImages()
{
   std::lock_guard<std::mutex> lock(mutex);
   queuedUrls.clear();
   for (std::string &url : missingUrls) {
      const bool isLoaded = textures.count(url) > 0;
      const bool isLoading = activeUrls.count(url) > 0;
      if (!isLoaded && !isLoading && !isWaitingToRetry(url)) {
         queuedUrls.push_back(std::move(url));
      }
   }
   missingUrls.clear();
   if (!queuedUrls.empty()) workAvailable.notify_all();
}

void TextureLoader::discardOldTextures()
{
   while (textureByteCount > kTextureMemoryLimitBytes) {
      auto oldestEntry = std::min_element(
         textures.begin(), textures.end(), [](const auto &first, const auto &second) {
            return first.second.lastUsedFrame < second.second.lastUsedFrame;
         });
      if (oldestEntry->second.lastUsedFrame == currentFrame) return;
      textureByteCount -= oldestEntry->second.byteCount;
      textures.erase(oldestEntry);
   }
}

void TextureLoader::rememberFailure(const std::string &url)
{
   Failure &failure = failures[url];
   // Each failure doubles the wait, so a server that is rejecting requests is not flooded.
   const int doublings = std::min(failure.attemptCount, kMaximumRetryDoublings);
   failure.retryMilliseconds = SDL_GetTicks64() + (kFirstRetryMilliseconds << doublings);
   if (network::isConnected()) ++failure.attemptCount;
}

bool TextureLoader::isWaitingToRetry(const std::string &url) const
{
   const auto failure = failures.find(url);
   return failure != failures.end() && SDL_GetTicks64() < failure->second.retryMilliseconds;
}

} // namespace gfx
