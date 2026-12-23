#include "pokemon_pictures.h"

namespace ui {

const std::string &pictureUrl(const api::PokemonSummary &pokemon, PictureKind kind)
{
   switch (kind) {
   case PictureKind::HomeShiny: return pokemon.homeShinyUrl;
   case PictureKind::SugimoriArt: return pokemon.sugimoriArtUrl;
   case PictureKind::GlobalLinkArt: return pokemon.globalLinkArtUrl;
   default: return pokemon.homeUrl;
   }
}

PictureKind availablePicture(const api::PokemonSummary &pokemon, PictureKind chosenKind)
{
   return pictureUrl(pokemon, chosenKind).empty() ? PictureKind::Home : chosenKind;
}

PictureKind nextPicture(const api::PokemonSummary &pokemon, PictureKind chosenKind)
{
   int kindIndex = static_cast<int>(availablePicture(pokemon, chosenKind));
   while (++kindIndex < kPictureKindCount) {
      const PictureKind kind = static_cast<PictureKind>(kindIndex);
      if (!pictureUrl(pokemon, kind).empty()) return kind;
   }
   return PictureKind::Home;
}

bool hasSeveralPictures(const api::PokemonSummary &pokemon)
{
   return nextPicture(pokemon, PictureKind::Home) != PictureKind::Home;
}

} // namespace ui
