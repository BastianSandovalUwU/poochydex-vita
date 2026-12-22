#pragma once

#include <string>

#include "localization/language.h"

// Official names of what the data only has as identifiers.
namespace localization {

// "great-tusk" -> "Great Tusk" and "Colmilargo"
LocalizedText pokemonName(const std::string &identifier);

struct FormName {
   // For the places that already say which kind of form it is: "Charizard X"
   LocalizedText shortName;
   // "Mega Charizard X" and "Mega-Charizard X"
   LocalizedText fullName;
};

// The identifier of an alternate form, like "charizard-mega-x", and the name of its species.
FormName formName(const std::string &identifier, const LocalizedText &speciesName);

// "legends-za" -> "Legends: Z-A" or "Leyendas: Z-A"
std::string gameName(const std::string &identifier, Language language);

// The ones that make a Pokemon evolve. "water-stone" -> "Water Stone" and "Piedra Agua"
std::string itemName(const std::string &identifier, Language language);
std::string moveName(const std::string &identifier, Language language);

// The PoochyDex API has the types in English: "Fire" -> "Fire" or "Fuego"
std::string typeName(const std::string &type, Language language);

} // namespace localization
