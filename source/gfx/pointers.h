#pragma once

#include <memory>

#include <SDL.h>

namespace gfx {

struct SurfaceDeleter {
   void operator()(SDL_Surface *surface) const { SDL_FreeSurface(surface); }
};

struct TextureDeleter {
   void operator()(SDL_Texture *texture) const { SDL_DestroyTexture(texture); }
};

using SurfacePointer = std::unique_ptr<SDL_Surface, SurfaceDeleter>;

// Must be released before the renderer that created it.
using TexturePointer = std::unique_ptr<SDL_Texture, TextureDeleter>;

} // namespace gfx
