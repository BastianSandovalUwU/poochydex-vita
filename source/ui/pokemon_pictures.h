#pragma once

#include <string>

#include "api/poochydex_api.h"

namespace ui {

// The pictures that the detail can show, in the order of the web app.
enum class PictureKind {
   Home,
   HomeShiny,
   SugimoriArt,
   GlobalLinkArt,
};
constexpr int kPictureKindCount = 4;

// Empty when the Pokemon does not have it.
const std::string &pictureUrl(const api::PokemonSummary &pokemon, PictureKind kind);

// The chosen one, or the Home model when the Pokemon does not have it.
PictureKind availablePicture(const api::PokemonSummary &pokemon, PictureKind chosenKind);

// The one after the picture that the Pokemon shows, without the ones that it does not have. The
// Home model follows the last one.
PictureKind nextPicture(const api::PokemonSummary &pokemon, PictureKind chosenKind);

// A few forms only have the Home model.
bool hasSeveralPictures(const api::PokemonSummary &pokemon);

} // namespace ui
