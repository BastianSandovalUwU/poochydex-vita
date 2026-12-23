#pragma once

#include <SDL.h>

#include "gfx/pointers.h"

namespace gfx {

struct RoundedRect {
   SDL_FRect area;
   // Half of the shortest side draws a circle or a pill.
   float radius;
   SDL_Color color;
   // Width in pixels of the fade at the border: 1 only smooths it, larger values blur it.
   float softness = 1.0f;
};

RoundedRect makeCircle(float centerLeft, float centerTop, float radius, SDL_Color color);

// Transparent canvas where shapes are painted once, to become a texture the GPU can reuse.
SurfacePointer createCanvas(int width, int height);

void paintRoundedRect(SDL_Surface *canvas, const RoundedRect &shape);

// Paints only the part of the shape that falls inside the clip area.
void paintRoundedRect(SDL_Surface *canvas, const RoundedRect &shape, const SDL_Rect &clipArea);

// Paints a figure in white with smooth borders, in a new square canvas. The function tells which
// points belong to it, from -1 to 1 in both axes.
SurfacePointer paintFigure(int size, bool (*isInside)(float left, float top));

} // namespace gfx
