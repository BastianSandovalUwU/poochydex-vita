#pragma once

#include <string>
#include <vector>

#include "api/pokemon_detail.h"
#include "localization/language.h"

namespace ui {

// The Pokedex entries that exist in a language, from the oldest game to the most recent one.
std::vector<const api::PokedexEntry *> findEntries(const api::PokemonDetail &detail,
                                                   localization::Language language);

// The entry of the chosen game, or the most recent one when the Pokemon is not in it. Returns
// nullptr when there are no entries.
const api::PokedexEntry *findShownEntry(const api::PokemonDetail &detail,
                                        localization::Language language,
                                        const std::string &chosenGame);

} // namespace ui
