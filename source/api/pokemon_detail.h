#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "localization/language.h"

namespace api {

using localization::LocalizedText;

struct PokemonAbility {
   // Name used by PokeAPI in its URLs, like "solar-power".
   std::string identifier;
   LocalizedText name;
   int slot = 0;
   bool isHidden = false;
};

// What the Pokedex of a game says about a Pokemon.
struct PokedexEntry {
   // Name used by PokeAPI, like "legends-za".
   std::string game;
   LocalizedText text;
};

constexpr int kStatCount = 6;

// What the list does not know about a Pokemon.
struct PokemonDetail {
   LocalizedText name;
   LocalizedText genus;
   // From the oldest game to the most recent one.
   std::vector<PokedexEntry> entries;
   // The copies saved by version 0.1.0 only have the most recent entry.
   bool hasAllEntries = true;
   // HP, Attack, Defense, Special Attack, Special Defense and Speed.
   std::array<int, kStatCount> stats = {};
   std::vector<PokemonAbility> abilities;
   int heightDecimeters = 0;
   int weightHectograms = 0;
};

// Format of the copies saved on the SD card.
std::string serializeDetail(const PokemonDetail &detail);
std::optional<PokemonDetail> parseSavedDetail(const std::string &savedJson);

std::string serializeText(const LocalizedText &text);
std::optional<LocalizedText> parseSavedText(const std::string &savedJson);

} // namespace api
