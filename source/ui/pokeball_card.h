#pragma once

#include <SDL.h>

#include "gfx/shapes.h"

namespace ui {

// Card that looks like a Poke Ball: red above, white below, and a black band with a button.
struct PokeballCard {
   SDL_FRect area;
   float cornerRadius;
   int bandHeight;
   float buttonOuterRadius;
   float buttonInnerRadius;
};

void paintPokeballCard(SDL_Surface *canvas, const PokeballCard &card);

// Shadow that falls below the card. It must be painted before the card.
void paintCardShadow(SDL_Surface *canvas, const PokeballCard &card);

} // namespace ui
