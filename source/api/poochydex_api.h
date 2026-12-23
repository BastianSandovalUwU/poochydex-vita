#pragma once

#include <optional>
#include <string>
#include <vector>

#include "localization/language.h"

namespace api {

constexpr const char *kPokemonListUrl = "https://poochy-dex-api-node-js.vercel.app/api/pokemon";
constexpr const char *kPokemonFormsUrl =
   "https://poochy-dex-api-node-js.vercel.app/api/pokemon-forms";

// The kinds of alternate forms that the list can show, in the order of the web app.
enum class FormGroup {
   Alola,
   Galar,
   Paldea,
   Hisui,
   Gigantamax,
   Mega,
};
constexpr int kFormGroupCount = 6;

struct PokemonSummary {
   int number = 0;
   int generationId = 0;
   // The alternate forms share the number and the generation of their species.
   bool isForm = false;
   // Only the forms that the list can show have it.
   std::optional<FormGroup> formGroup;
   // What identifies it in PokeAPI. It is a number, because some of the names in the PoochyDex API
   // ("frillish") are different there ("frillish-male"). Only the forms that the app does not know
   // have a name.
   std::string pokeApiName;
   // The one of its species, for the places that already say which form it is: "Raichu". Only the
   // species with several Mega Evolutions add something: "Charizard X"
   localization::LocalizedText name;
   // "Alolan Raichu" and "Raichu de Alola"
   localization::LocalizedText fullName;
   std::string type;
   std::string type2;
   std::string iconUrl;
   std::string homeUrl;
   std::string homeShinyUrl;
   // Only some Pokemon have them.
   std::string sugimoriArtUrl;
   std::string globalLinkArtUrl;
};

// "meowth-galar" -> Galar. Empty for the forms that are in no group.
std::optional<FormGroup> findFormGroup(const std::string &identifier);

// Both return an empty list when the JSON does not have the expected shape.
std::vector<PokemonSummary> parsePokemonList(const std::string &responseBody);

// Leaves out the forms that the app does not know and the ones whose species is not in the list.
std::vector<PokemonSummary> parsePokemonForms(const std::string &responseBody,
                                              const std::vector<PokemonSummary> &speciesList);

// The forms in no group that the PoochyDex API lacks. Their pictures are the ones of PokeAPI.
std::vector<PokemonSummary> makeMissingForms(const std::vector<PokemonSummary> &parsedForms,
                                             const std::vector<PokemonSummary> &speciesList);

} // namespace api
