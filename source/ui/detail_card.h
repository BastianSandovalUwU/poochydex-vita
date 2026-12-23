#pragma once

#include "api/pokemon_detail.h"
#include "api/poochydex_api.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "localization/language.h"
#include "ui/pokemon_pictures.h"
#include "ui/type_badges.h"

namespace ui {

// Big version of the card of the list: number, picture, types, height and weight.
class DetailCard {
public:
   static constexpr int kWidth = 400;
   static constexpr int kHeight = 580;

   DetailCard(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader);

   // The detail is null while it loads.
   void draw(const api::PokemonSummary &pokemon, const api::PokemonDetail *detail,
             localization::Language language, PictureKind chosenPicture, float left, float top);

private:
   std::string titleOf(const api::PokemonSummary &pokemon, PictureKind kind,
                       localization::Language language);
   void drawTitle(const std::string &title, float left, float top);
   void drawPicture(const api::PokemonSummary &pokemon, PictureKind kind, float left, float top);
   void drawPlaceholder(const api::PokemonSummary &pokemon, PictureKind kind, float left,
                        float top);
   void drawInPictureArea(SDL_Texture *picture, float size, float left, float top);
   void drawMeasure(const char *label, const std::string &value, float left, float top);

   gfx::Renderer &renderer;
   gfx::TextureLoader &textureLoader;
   TypeBadges typeBadges;
   gfx::TexturePointer background;
   gfx::TexturePointer artFrame;
};

} // namespace ui
