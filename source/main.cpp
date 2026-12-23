#include <SDL.h>
#include <SDL_image.h>

#include "cache/sd_cache.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "net/http.h"
#include "net/network.h"
#include "ui/app.h"
#include "ui/theme.h"

namespace {

constexpr float kMillisecondsPerSecond = 1000.0f;
constexpr int kImageWorkers = 4;

void discardSdlEvents()
{
   SDL_Event event;
   while (SDL_PollEvent(&event)) {}
}

// It never ends: the console closes the app without telling it.
[[noreturn]] void runMainLoop(gfx::Renderer &renderer)
{
   gfx::TextureLoader textures(renderer, kImageWorkers);
   ui::App app(renderer, textures);
   input::Gamepad gamepad;

   uint64_t previousMilliseconds = SDL_GetTicks64();
   while (true) {
      discardSdlEvents();

      const uint64_t currentMilliseconds = SDL_GetTicks64();
      const float elapsedSeconds =
         (currentMilliseconds - previousMilliseconds) / kMillisecondsPerSecond;
      previousMilliseconds = currentMilliseconds;

      gamepad.update(elapsedSeconds);
      if (network::update()) app.retry(gamepad);
      app.update(gamepad, elapsedSeconds);

      renderer.beginFrame(ui::kBackgroundColor);
      app.draw();
      renderer.endFrame();
      textures.update();
   }
}

} // namespace

int main()
{
   network::initialize();
   http::initialize();
   cache::initialize();

   gfx::Renderer renderer;
   if (!renderer.initialize()) {
      const std::string startupError = SDL_GetError();
      SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Poochydex Vita could not start",
                               startupError.c_str(), nullptr);
      return 1;
   }

   // IMG_Init is not thread-safe: it has to finish before any texture loader starts decoding.
   IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
   runMainLoop(renderer);
}
