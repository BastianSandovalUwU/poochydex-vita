#include "pokeball_card.h"

#include "gfx/renderer.h"
#include "ui/theme.h"

namespace ui {

namespace {

constexpr SDL_Color kShadowColor = {0, 0, 0, 140};
constexpr float kShadowDrop = 2;
constexpr float kShadowSoftness = 10;

} // namespace

void paintPokeballCard(SDL_Surface *canvas, const PokeballCard &card)
{
   const float centerLeft = card.area.x + card.area.w / 2;
   const float centerTop = card.area.y + card.area.h / 2;
   const int middle = (int)centerTop;
   const SDL_Rect topHalf = {0, 0, canvas->w, middle};
   const SDL_Rect bottomHalf = {0, middle, canvas->w, canvas->h - middle};
   const SDL_Rect band = {0, middle - card.bandHeight / 2, canvas->w, card.bandHeight};

   gfx::paintRoundedRect(canvas, {card.area, card.cornerRadius, kPokeballRedColor}, topHalf);
   gfx::paintRoundedRect(canvas, {card.area, card.cornerRadius, gfx::kWhite}, bottomHalf);
   gfx::paintRoundedRect(canvas, {card.area, card.cornerRadius, gfx::kBlack}, band);
   gfx::paintRoundedRect(
      canvas, gfx::makeCircle(centerLeft, centerTop, card.buttonOuterRadius, gfx::kBlack));
   gfx::paintRoundedRect(
      canvas, gfx::makeCircle(centerLeft, centerTop, card.buttonInnerRadius, gfx::kWhite));
}

void paintCardShadow(SDL_Surface *canvas, const PokeballCard &card)
{
   gfx::RoundedRect shadow = {card.area, card.cornerRadius, kShadowColor, kShadowSoftness};
   shadow.area.y += kShadowDrop;
   gfx::paintRoundedRect(canvas, shadow);
}

} // namespace ui
