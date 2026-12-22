#pragma once

#include <cstdint>

#include "gfx/renderer.h"

namespace ui {

// Spinning Poke Ball, like the one in the web app.
class LoadingSpinner {
public:
   static constexpr int kSize = 96;

   explicit LoadingSpinner(gfx::Renderer &targetRenderer);

   void draw(float left, float top);

   // In the center of the area, but only when the wait is long: what is saved takes a few
   // milliseconds, and the spinner would only be a flash. Call finishWaiting() when it ends.
   void drawWaiting(const SDL_FRect &area);
   void finishWaiting();

private:
   gfx::Renderer &renderer;
   gfx::TexturePointer pokeball;
   bool isWaiting = false;
   uint64_t waitStartMilliseconds = 0;
};

} // namespace ui
