#pragma once

#include "api/pokemon_detail.h"
#include "api/poochydex_api.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "localization/language.h"
#include "ui/type_badges.h"

namespace ui {

// Big version of the card of the list: number, Home model, types, height and weight.
class DetailCard {
public:
   static constexpr int kWidth = 400;
   static constexpr int kHeight = 580;

   DetailCard(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader);

   // The detail is null while it loads.
   void draw(const api::PokemonSummary &pokemon, const api::PokemonDetail *detail,
             localization::Language language, bool isShiny, float left, float top);

private:
   void drawTitle(const std::string &title, float left, float top);
   void drawModel(const api::PokemonSummary &pokemon, SDL_Texture *model, float left, float top);
   void drawMeasure(const char *label, const std::string &value, float left, float top);

   gfx::Renderer &renderer;
   gfx::TextureLoader &textureLoader;
   TypeBadges typeBadges;
   gfx::TexturePointer background;
};

} // namespace ui
