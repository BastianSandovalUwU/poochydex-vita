#include "pokeapi.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iterator>
#include <string_view>

#include "api/json.h"
#include "api/poochydex_api.h"

namespace api {

namespace {

constexpr const char *kApiUrl = "https://pokeapi.co/api/v2/";
constexpr const char *kPicturesUrl =
   "https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/";
constexpr const char *kModelsFolder = "other/home/";
constexpr const char *kShinyModelsFolder = "other/home/shiny/";

constexpr const char *kCriesUrl =
   "https://raw.githubusercontent.com/PokeAPI/cries/main/cries/pokemon/";
constexpr const char *kCurrentCriesFolder = "latest/";
constexpr const char *kOldCriesFolder = "legacy/";
constexpr int kLastSpeciesWithOldCry = 649;
constexpr int kFirstForm = 10001;
constexpr int kLastFormWithOldCry = 10024;
constexpr std::string_view kMovesStart = "\"moves\":[";
constexpr int kWholePercentage = 100;

// Only seen at the end of a line.
constexpr std::string_view kSoftHyphen = "\u00AD";
// The only words of the Spanish entries that keep their hyphen at the end of a line.
constexpr const char *kSpanishCompoundStarts[] = {"casco-", "súper-", "tipo-"};

// The moves are most of the response, up to 700 KB, and are not used. Parsing them would need
// several MB of memory. Their names and URLs never have brackets.
void removeMoves(std::string &responseBody)
{
   const size_t movesStart = responseBody.find(kMovesStart);
   if (movesStart == std::string::npos) return;

   const size_t firstMove = movesStart + kMovesStart.size();
   size_t movesEnd = firstMove;
   for (int openBrackets = 1; movesEnd < responseBody.size(); ++movesEnd) {
      if (responseBody[movesEnd] == '[') ++openBrackets;
      if (responseBody[movesEnd] == ']' && --openBrackets == 0) break;
   }
   responseBody.erase(firstMove, movesEnd - firstMove);
}

// Returns nullptr when the entry is in a language the app does not have.
std::string *selectLanguage(json_t *entry, LocalizedText &text)
{
   const std::string language = json::readString(json_object_get(entry, "language"), "name");
   if (language == "en") return &text.english;
   if (language == "es") return &text.spanish;
   return nullptr;
}

LocalizedText readTexts(json_t *entries, const char *textKey)
{
   LocalizedText text;
   size_t entryIndex;
   json_t *entry;
   json_array_foreach(entries, entryIndex, entry) {
      std::string *localizedText = selectLanguage(entry, text);
      if (localizedText) *localizedText = json::readString(entry, textKey);
   }
   return text;
}

bool isBlank(char character)
{
   return character == ' ' || character == '\n' || character == '\f';
}

size_t skipBlanks(const std::string &text, size_t position)
{
   while (position < text.size() && isBlank(text[position])) ++position;
   return position;
}

bool endsWith(const std::string &text, const std::string &ending)
{
   return text.size() >= ending.size() &&
          text.compare(text.size() - ending.size(), ending.size(), ending) == 0;
}

// "capu-" and "llo" are one word, but "casco-" and "calavera" are two.
bool isWordSplit(const std::string &textBefore, char nextCharacter)
{
   const bool isCompound =
      std::any_of(std::begin(kSpanishCompoundStarts), std::end(kSpanishCompoundStarts),
                  [&](const char *start) { return endsWith(textBefore, start); });
   return !isCompound && !std::isupper((unsigned char)nextCharacter);
}

// The games split the text in lines and pages for their own screens, and also some of its words.
std::string joinLines(const std::string &text, bool isSpanish)
{
   std::string joinedText;
   size_t position = skipBlanks(text, 0);
   while (position < text.size()) {
      if (text.compare(position, kSoftHyphen.size(), kSoftHyphen) == 0) {
         position = skipBlanks(text, position + kSoftHyphen.size());
         continue;
      }
      if (!isBlank(text[position])) {
         joinedText += text[position++];
         continue;
      }
      position = skipBlanks(text, position);
      if (position == text.size()) break;
      if (!endsWith(joinedText, "-")) {
         joinedText += ' ';
      } else if (isSpanish && isWordSplit(joinedText, text[position])) {
         joinedText.pop_back();
      }
   }
   return joinedText;
}

// PokeAPI sorts them by game, and has one for each language.
void readPokedexEntries(json_t *entriesJson, std::vector<PokedexEntry> &entries)
{
   size_t entryIndex;
   json_t *entryJson;
   json_array_foreach(entriesJson, entryIndex, entryJson) {
      LocalizedText text;
      std::string *localizedText = selectLanguage(entryJson, text);
      if (!localizedText) continue;
      const bool isSpanish = localizedText == &text.spanish;
      *localizedText = joinLines(json::readString(entryJson, "flavor_text"), isSpanish);

      const std::string game = json::readString(json_object_get(entryJson, "version"), "name");
      const auto gameEntry =
         std::find_if(entries.begin(), entries.end(),
                      [&](const PokedexEntry &entry) { return entry.game == game; });
      if (gameEntry == entries.end()) {
         entries.push_back({game, text});
      } else {
         *selectLanguage(entryJson, gameEntry->text) = *localizedText;
      }
   }
}

void readAbilities(json_t *abilities, PokemonDetail &detail)
{
   size_t abilityIndex;
   json_t *abilityJson;
   json_array_foreach(abilities, abilityIndex, abilityJson) {
      PokemonAbility ability;
      ability.identifier = json::readString(json_object_get(abilityJson, "ability"), "name");
      ability.slot = json::readInteger(abilityJson, "slot");
      ability.isHidden = json::readBoolean(abilityJson, "is_hidden");
      detail.abilities.push_back(std::move(ability));
   }
}

// PokeAPI has most values as an object with its name, or null.
std::string readName(json_t *object, const char *key)
{
   return json::readString(json_object_get(object, key), "name");
}

// "https://pokeapi.co/api/v2/pokemon-species/133/" -> 133
int readNumberInUrl(json_t *object)
{
   const std::string url = json::readString(object, "url");
   const size_t numberStart = url.find_last_of('/', url.find_last_not_of('/'));
   return numberStart == std::string::npos ? 0 : std::atoi(url.c_str() + numberStart + 1);
}

// The regional forms do not have their own family in PokeAPI: they are other ways of evolving.
bool isRegionalWay(json_t *way)
{
   return json_is_object(json_object_get(way, "region")) ||
          findFormGroup(readName(way, "required_pokemon_form"));
}

// The ones that work in the most recent games, and for the most common form when it evolves.
std::vector<json_t *> selectWays(json_t *details)
{
   std::vector<json_t *> commonWays;
   std::vector<json_t *> regionalWays;
   size_t wayIndex;
   json_t *way;
   json_array_foreach(details, wayIndex, way) {
      if (!json::readBoolean(way, "is_default")) continue;
      (isRegionalWay(way) ? regionalWays : commonWays).push_back(way);
   }
   return commonWays.empty() ? regionalWays : commonWays;
}

// Only has the values that are the same in all the ways.
json::ValuePointer intersectWays(const std::vector<json_t *> &ways)
{
   json::ValuePointer sharedWay(json_copy(ways.front()));
   const char *key;
   json_t *value;
   json_object_foreach(ways.front(), key, value) {
      const bool isShared = std::all_of(ways.begin(), ways.end(), [&](json_t *way) {
         return json_equal(json_object_get(way, key), value);
      });
      if (!isShared) json_object_del(sharedWay.get(), key);
   }
   return sharedWay;
}

std::vector<std::string> readItems(const std::vector<json_t *> &ways)
{
   std::vector<std::string> items;
   for (json_t *way : ways) {
      for (const char *key : {"item", "held_item"}) {
         const std::string item = readName(way, key);
         const bool isRepeated = std::find(items.begin(), items.end(), item) != items.end();
         if (!item.empty() && !isRepeated) items.push_back(item);
      }
   }
   return items;
}

std::string readMove(json_t *way)
{
   const std::string knownMove = readName(way, "known_move");
   return knownMove.empty() ? readName(way, "used_move") : knownMove;
}

EvolutionMethod readEvolutionMethod(const std::vector<json_t *> &ways)
{
   const json::ValuePointer sharedWay = intersectWays(ways);
   json_t *way = sharedWay.get();
   EvolutionMethod method;
   method.trigger = readName(way, "trigger");
   method.items = readItems(ways);
   method.move = readMove(way);
   method.moveType = readName(way, "known_move_type");
   method.partySpecies = readName(way, "party_species");
   method.partyType = readName(way, "party_type");
   method.tradeSpecies = readName(way, "trade_species");
   method.timeOfDay = json::readString(way, "time_of_day");
   method.requiredForm = readName(way, "required_pokemon_form");
   method.level = json::readInteger(way, "min_level");
   method.stepCount = json::readInteger(way, "min_steps");
   method.moveCount = json::readInteger(way, "min_move_count");
   method.lostHealth = json::readInteger(way, "min_damage_taken");
   method.gender = json::readInteger(way, "gender");
   if (json_is_integer(json_object_get(way, "relative_physical_stats"))) {
      method.attackComparison = json::readInteger(way, "relative_physical_stats");
   }
   method.needsFriendship = json::readInteger(way, "min_happiness") > 0;
   method.needsRain = json::readBoolean(way, "needs_overworld_rain");
   method.needsUpsideDownConsole = json::readBoolean(way, "turn_upside_down");
   method.needsMultiplayer = json::readBoolean(way, "needs_multiplayer");
   const int percentage =
      json::readInteger(json_object_get(way, "condition_expression"), "percentage_chance");
   method.isRandom = percentage > 0 && percentage < kWholePercentage;
   return method;
}

void addMember(json_t *chain, int parentIndex, EvolutionFamily &family)
{
   EvolutionMember member;
   member.number = readNumberInUrl(json_object_get(chain, "species"));
   const std::vector<json_t *> ways = selectWays(json_object_get(chain, "evolution_details"));
   // Manaphy is in the family of Phione, but neither of them evolves.
   if (!ways.empty()) {
      member.parentIndex = parentIndex;
      member.method = readEvolutionMethod(ways);
   }
   const int memberIndex = (int)family.size();
   family.push_back(std::move(member));

   size_t evolutionIndex;
   json_t *evolution;
   json_array_foreach(json_object_get(chain, "evolves_to"), evolutionIndex, evolution) {
      addMember(evolution, memberIndex, family);
   }
}

std::string pictureUrl(const char *folder, int pokeApiNumber)
{
   return std::string(kPicturesUrl) + folder + std::to_string(pokeApiNumber) + ".png";
}

} // namespace

std::string pokemonUrl(const std::string &pokeApiName)
{
   return std::string(kApiUrl) + "pokemon/" + pokeApiName + "/";
}

std::string abilityUrl(const std::string &identifier)
{
   return std::string(kApiUrl) + "ability/" + identifier + "/";
}

std::string speciesUrl(int number)
{
   return std::string(kApiUrl) + "pokemon-species/" + std::to_string(number) + "/";
}

std::string iconUrl(int pokeApiNumber)
{
   return pictureUrl("", pokeApiNumber);
}

std::string modelUrl(int pokeApiNumber)
{
   return pictureUrl(kModelsFolder, pokeApiNumber);
}

std::string shinyModelUrl(int pokeApiNumber)
{
   return pictureUrl(kShinyModelsFolder, pokeApiNumber);
}

std::string cryUrl(const Cry &cry)
{
   const char *folder = cry.kind == CryKind::Old ? kOldCriesFolder : kCurrentCriesFolder;
   return std::string(kCriesUrl) + folder + cry.pokeApiName + ".ogg";
}

bool hasOldCry(const std::string &pokeApiName)
{
   const int number = std::atoi(pokeApiName.c_str());
   return number <= kLastSpeciesWithOldCry ||
          (number >= kFirstForm && number <= kLastFormWithOldCry);
}

bool readPokemon(std::string responseBody, PokemonDetail &detail, std::string &speciesUrl)
{
   removeMoves(responseBody);
   const json::ValuePointer root = json::parse(responseBody);
   json_t *stats = json_object_get(root.get(), "stats");
   if (json_array_size(stats) != kStatCount) return false;

   for (int statIndex = 0; statIndex < kStatCount; ++statIndex) {
      detail.stats[statIndex] = json::readInteger(json_array_get(stats, statIndex), "base_stat");
   }
   detail.heightDecimeters = json::readInteger(root.get(), "height");
   detail.weightHectograms = json::readInteger(root.get(), "weight");
   readAbilities(json_object_get(root.get(), "abilities"), detail);
   speciesUrl = json::readString(json_object_get(root.get(), "species"), "url");
   return !speciesUrl.empty();
}

bool readSpecies(const std::string &responseBody, PokemonDetail &detail)
{
   const json::ValuePointer root = json::parse(responseBody);
   detail.name = readTexts(json_object_get(root.get(), "names"), "name");
   detail.genus = readTexts(json_object_get(root.get(), "genera"), "genus");
   readPokedexEntries(json_object_get(root.get(), "flavor_text_entries"), detail.entries);
   return !detail.name.english.empty();
}

bool readAbilityName(const std::string &responseBody, LocalizedText &name)
{
   const json::ValuePointer root = json::parse(responseBody);
   name = readTexts(json_object_get(root.get(), "names"), "name");
   return !name.english.empty();
}

std::string readEvolutionUrl(const std::string &responseBody)
{
   const json::ValuePointer root = json::parse(responseBody);
   return json::readString(json_object_get(root.get(), "evolution_chain"), "url");
}

EvolutionFamily readEvolutionFamily(const std::string &responseBody)
{
   const json::ValuePointer root = json::parse(responseBody);
   json_t *chain = json_object_get(root.get(), "chain");
   EvolutionFamily family;
   if (chain) addMember(chain, -1, family);
   const bool isComplete = std::all_of(family.begin(), family.end(), [](const auto &member) {
      return member.number > 0;
   });
   return isComplete ? family : EvolutionFamily();
}

} // namespace api
