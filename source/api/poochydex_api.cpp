#include "poochydex_api.h"

#include <algorithm>
#include <cstring>
#include <iterator>

#include "api/json.h"
#include "api/known_forms.h"
#include "api/pokeapi.h"
#include "localization/names.h"

namespace api {

namespace {

constexpr const char *kNameKey = "name";
constexpr const char *kUrlStart = "https://";
constexpr const char *kImgurPageUrl = "https://imgur.com/";
constexpr const char *kImgurPictureUrl = "https://i.imgur.com/";

// In the order of FormGroup.
constexpr const char *kFormGroupIdentifiers[] = {"-alola", "-galar", "-paldea",
                                                 "-hisui", "-gmax",  "-mega"};
static_assert(std::size(kFormGroupIdentifiers) == kFormGroupCount);

bool startsWith(const std::string &text, const char *start)
{
   return text.compare(0, std::strlen(start), start) == 0;
}

// Some forms have an incomplete address, and others the one of a page that redirects to the
// picture, which would need two requests.
std::string readPictureUrl(json_t *sprites, const char *key)
{
   const std::string url = json::readString(sprites, key);
   if (!startsWith(url, kUrlStart)) return "";
   if (!startsWith(url, kImgurPageUrl)) return url;
   return kImgurPictureUrl + url.substr(std::strlen(kImgurPageUrl));
}

// What a Pokemon and an alternate form have in common.
PokemonSummary readSummary(json_t *pokemonJson)
{
   PokemonSummary pokemon;
   pokemon.number = json::readInteger(pokemonJson, "number");
   pokemon.type = json::readString(pokemonJson, "type");
   pokemon.type2 = json::readString(pokemonJson, "type2");

   json_t *sprites = json_object_get(pokemonJson, "sprites");
   pokemon.iconUrl = readPictureUrl(sprites, "iconUrl");
   pokemon.homeUrl = readPictureUrl(sprites, "homeUrl");
   pokemon.homeShinyUrl = readPictureUrl(sprites, "homeShinyUrl");
   pokemon.sugimoriArtUrl = readPictureUrl(sprites, "sugimoriArt");
   pokemon.globalLinkArtUrl = readPictureUrl(sprites, "globalLinkArt");
   return pokemon;
}

PokemonSummary readPokemon(json_t *pokemonJson)
{
   PokemonSummary pokemon = readSummary(pokemonJson);
   pokemon.generationId = json::readInteger(pokemonJson, "generationId");
   pokemon.pokeApiName = std::to_string(pokemon.number);
   pokemon.name = localization::pokemonName(json::readString(pokemonJson, kNameKey));
   pokemon.fullName = pokemon.name;
   // The PoochyDex API only has the shiny models of the first four generations.
   if (pokemon.homeShinyUrl.empty()) pokemon.homeShinyUrl = shinyModelUrl(pokemon.number);
   return pokemon;
}

// The PoochyDex API lacks the types and the pictures of many forms.
void completeForm(PokemonSummary &pokemon, const KnownForm &knownForm)
{
   if (pokemon.type.empty()) {
      pokemon.type = knownForm.type;
      pokemon.type2 = knownForm.type2;
   }
   if (pokemon.iconUrl.empty()) pokemon.iconUrl = iconUrl(knownForm.pokeApiNumber);
   if (pokemon.homeUrl.empty()) pokemon.homeUrl = modelUrl(knownForm.pokeApiNumber);
   if (pokemon.homeShinyUrl.empty() && hasShinyModel(knownForm)) {
      pokemon.homeShinyUrl = shinyModelUrl(knownForm.pokeApiNumber);
   }
}

// Adds what the PoochyDex API does not say about a form.
PokemonSummary describeForm(PokemonSummary pokemon, const std::string &identifier,
                            const PokemonSummary &species)
{
   pokemon.number = species.number;
   pokemon.generationId = species.generationId;
   pokemon.isForm = true;

   localization::FormName formName = localization::formName(identifier, species.name);
   pokemon.name = std::move(formName.shortName);
   pokemon.fullName = std::move(formName.fullName);

   const KnownForm *knownForm = findKnownForm(identifier);
   pokemon.pokeApiName = knownForm ? std::to_string(knownForm->pokeApiNumber) : identifier;
   if (knownForm) completeForm(pokemon, *knownForm);
   return pokemon;
}

// Returns nullptr when there is no species with that number.
const PokemonSummary *findSpecies(const std::vector<PokemonSummary> &speciesList, int number)
{
   for (const PokemonSummary &species : speciesList) {
      if (species.number == number) return &species;
   }
   return nullptr;
}

} // namespace

std::optional<FormGroup> findFormGroup(const std::string &identifier)
{
   for (int groupIndex = 0; groupIndex < kFormGroupCount; ++groupIndex) {
      if (identifier.find(kFormGroupIdentifiers[groupIndex]) != std::string::npos) {
         return static_cast<FormGroup>(groupIndex);
      }
   }
   return std::nullopt;
}

std::vector<PokemonSummary> parsePokemonList(const std::string &responseBody)
{
   std::vector<PokemonSummary> pokemonList;
   const json::ValuePointer root = json::parse(responseBody);
   json_t *pokemonArray = json_object_get(root.get(), "data");
   pokemonList.reserve(json_array_size(pokemonArray));

   size_t pokemonIndex;
   json_t *pokemonJson;
   json_array_foreach(pokemonArray, pokemonIndex, pokemonJson) {
      PokemonSummary pokemon = readPokemon(pokemonJson);
      if (!pokemon.name.english.empty()) pokemonList.push_back(std::move(pokemon));
   }
   return pokemonList;
}

std::vector<PokemonSummary> parsePokemonForms(const std::string &responseBody,
                                              const std::vector<PokemonSummary> &speciesList)
{
   std::vector<PokemonSummary> forms;
   const json::ValuePointer root = json::parse(responseBody);
   json_t *formArray = json_object_get(root.get(), "data");
   forms.reserve(json_array_size(formArray));

   size_t formIndex;
   json_t *formJson;
   json_array_foreach(formArray, formIndex, formJson) {
      const std::string identifier = json::readString(formJson, kNameKey);
      const PokemonSummary *species =
         findSpecies(speciesList, json::readInteger(formJson, "number"));
      const std::optional<FormGroup> formGroup = findFormGroup(identifier);
      if (!species || (!formGroup && !findKnownForm(identifier))) continue;
      forms.push_back(describeForm(readSummary(formJson), identifier, *species));
      forms.back().formGroup = formGroup;
   }
   return forms;
}

std::vector<PokemonSummary> makeMissingForms(const std::vector<PokemonSummary> &parsedForms,
                                             const std::vector<PokemonSummary> &speciesList)
{
   std::vector<PokemonSummary> missingForms;
   for (const OtherForm &otherForm : otherForms()) {
      const std::string pokeApiName = std::to_string(otherForm.form.pokeApiNumber);
      const bool isParsed = std::any_of(
         parsedForms.begin(), parsedForms.end(),
         [&](const PokemonSummary &parsedForm) { return parsedForm.pokeApiName == pokeApiName; });
      const PokemonSummary *species = findSpecies(speciesList, otherForm.speciesNumber);
      if (isParsed || !species) continue;
      missingForms.push_back(describeForm({}, otherForm.form.identifier, *species));
   }
   return missingForms;
}

} // namespace api
