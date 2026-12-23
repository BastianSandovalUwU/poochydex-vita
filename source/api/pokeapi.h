#pragma once

#include <string>

#include "api/cry.h"
#include "api/evolution_family.h"
#include "api/pokemon_detail.h"

// Requests to https://pokeapi.co
namespace api {

// Accepts a number or an identifier, like the pokeApiName of a PokemonSummary.
std::string pokemonUrl(const std::string &pokeApiName);
std::string abilityUrl(const std::string &identifier);
std::string speciesUrl(int number);

// Pictures in the same styles as the ones of the PoochyDex API. The forms have numbers from 10001
// on.
std::string iconUrl(int pokeApiNumber);
std::string modelUrl(int pokeApiNumber);
std::string shinyModelUrl(int pokeApiNumber);

// The files are called ".ogg", but some are MP3 or WAV.
std::string cryUrl(const Cry &cry);
bool hasOldCry(const std::string &pokeApiName);

// Each one adds to the detail what its response has, and returns false when the response does not
// have the expected shape. The abilities only get their identifier: readAbilityName has the name.
bool readPokemon(std::string responseBody, PokemonDetail &detail, std::string &speciesUrl);
bool readSpecies(const std::string &responseBody, PokemonDetail &detail);
bool readAbilityName(const std::string &responseBody, LocalizedText &name);

// They return an empty value when the response does not have the expected shape.
std::string readEvolutionUrl(const std::string &responseBody);
EvolutionFamily readEvolutionFamily(const std::string &responseBody);

} // namespace api
