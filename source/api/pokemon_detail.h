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

constexpr int kStatCount = 6;

// What the list does not know about a Pokemon.
struct PokemonDetail {
   LocalizedText name;
   LocalizedText genus;
   LocalizedText entryText;
   // Name used by PokeAPI for the game the entry comes from, like "legends-za".
   LocalizedText entryGame;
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
