#pragma once

#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <SDL.h>

#include "gfx/pointers.h"
#include "gfx/renderer.h"

namespace http {
class Client;
}

namespace gfx {

// Turns image URLs into textures without blocking the main loop. Worker threads read the image
// from the SD card, or download and save it, and decode it; the main thread only uploads the
// pixels, because SDL textures must be created on the thread that renders. SDL_image has to be
// initialized before creating it and until it is destroyed.
class TextureLoader {
public:
   // Loads as many images at the same time as workers it has.
   TextureLoader(Renderer &targetRenderer, int workerCount);
   ~TextureLoader();
   TextureLoader(const TextureLoader &) = delete;
   TextureLoader &operator=(const TextureLoader &) = delete;

   // Returns nullptr while the image is not ready. Ask for it again on every frame: images are
   // loaded in the order of the last frame's requests, and the ones no longer requested are
   // dropped from the queue.
   SDL_Texture *find(const std::string &url);

   // Returns nullptr when the image is not ready, without asking for it.
   SDL_Texture *findLoaded(const std::string &url);

   // True when the last attempt to load the image failed. It is tried again after a while.
   bool hasFailed(const std::string &url) const;

   // Call it once per frame, after drawing.
   void update();

private:
   struct LoadedTexture {
      TexturePointer texture;
      size_t byteCount = 0;
      uint32_t lastUsedFrame = 0;
   };

   struct DecodedImage {
      std::string url;
      SurfacePointer surface;
   };

   struct Failure {
      int attemptCount = 0;
      uint64_t retryMilliseconds = 0;
   };

   void runWorker();
   void uploadDecodedImages();
   void queueMissingImages();
   void discardOldTextures();
   void rememberFailure(const std::string &url);
   bool isWaitingToRetry(const std::string &url) const;

   Renderer &renderer;

   // Only used by the main thread.
   std::unordered_map<std::string, LoadedTexture> textures;
   std::unordered_map<std::string, Failure> failures;
   std::vector<std::string> missingUrls;
   size_t textureByteCount = 0;
   uint32_t currentFrame = 0;

   // Shared with the workers and protected by the mutex.
   std::mutex mutex;
   std::condition_variable workAvailable;
   std::deque<std::string> queuedUrls;
   std::unordered_set<std::string> activeUrls;
   std::deque<DecodedImage> decodedImages;
   bool isStopping = false;

   std::vector<std::thread> workers;
};

} // namespace gfx
