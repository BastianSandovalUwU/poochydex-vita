#pragma once

#include <string>

#include "api/poochydex_api.h"
#include "gfx/renderer.h"
#include "localization/language.h"

namespace ui {

struct TypeBadgeStyle {
   int width;
   int height;
   float cornerRadius;
   float gap;
   gfx::FontSize fontSize;
};

// Colored labels with the types of a Pokemon.
class TypeBadges {
public:
   TypeBadges(gfx::Renderer &targetRenderer, const TypeBadgeStyle &badgeStyle);

   // Draws one or two labels, centered around that position. Nothing when the types are unknown.
   void draw(const api::PokemonSummary &pokemon, localization::Language language,
             float centerLeft, float top);

private:
   void drawBadge(const std::string &type, localization::Language language, float left,
                  float top);

   gfx::Renderer &renderer;
   TypeBadgeStyle style;
   gfx::TexturePointer background;
};

} // namespace ui
