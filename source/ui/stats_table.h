#pragma once

#include <array>

#include "api/pokemon_detail.h"
#include "gfx/renderer.h"
#include "localization/language.h"

namespace ui {

// Base stats of a Pokemon, each one with its value and a bar, and their total.
class StatsTable {
public:
   explicit StatsTable(gfx::Renderer &targetRenderer);

   void draw(const std::array<int, api::kStatCount> &stats, localization::Language language,
             const SDL_FRect &area);

private:
   void drawRow(const char *label, int value, float left, float top);
   void drawBar(int left, int top, int width, SDL_Color color);

   gfx::Renderer &renderer;
   gfx::TexturePointer bar;
};

} // namespace ui
