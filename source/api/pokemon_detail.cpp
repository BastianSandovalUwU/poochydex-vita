#include "pokemon_detail.h"

#include "api/json.h"

namespace api {

namespace {

json_t *packText(const LocalizedText &text)
{
   return json_pack("{s:s, s:s}", "english", text.english.c_str(), "spanish",
                    text.spanish.c_str());
}

LocalizedText readText(json_t *textJson)
{
   return {json::readString(textJson, "english"), json::readString(textJson, "spanish")};
}

json_t *packAbility(const PokemonAbility &ability)
{
   return json_pack("{s:s, s:o, s:i, s:b}", "identifier", ability.identifier.c_str(), "name",
                    packText(ability.name), "slot", ability.slot, "isHidden",
                    (int)ability.isHidden);
}

PokemonAbility readAbility(json_t *abilityJson)
{
   PokemonAbility ability;
   ability.identifier = json::readString(abilityJson, "identifier");
   ability.name = readText(json_object_get(abilityJson, "name"));
   ability.slot = json::readInteger(abilityJson, "slot");
   ability.isHidden = json::readBoolean(abilityJson, "isHidden");
   return ability;
}

} // namespace

std::string serializeDetail(const PokemonDetail &detail)
{
   json_t *stats = json_array();
   for (int stat : detail.stats) json_array_append_new(stats, json_integer(stat));

   json_t *abilities = json_array();
   for (const PokemonAbility &ability : detail.abilities) {
      json_array_append_new(abilities, packAbility(ability));
   }

   const json::ValuePointer root(json_object());
   json_object_set_new(root.get(), "name", packText(detail.name));
   json_object_set_new(root.get(), "genus", packText(detail.genus));
   json_object_set_new(root.get(), "entryText", packText(detail.entryText));
   json_object_set_new(root.get(), "entryGame", packText(detail.entryGame));
   json_object_set_new(root.get(), "stats", stats);
   json_object_set_new(root.get(), "abilities", abilities);
   json_object_set_new(root.get(), "heightDecimeters", json_integer(detail.heightDecimeters));
   json_object_set_new(root.get(), "weightHectograms", json_integer(detail.weightHectograms));
   return json::serialize(root.get());
}

std::optional<PokemonDetail> parseSavedDetail(const std::string &savedJson)
{
   const json::ValuePointer root = json::parse(savedJson);
   json_t *stats = json_object_get(root.get(), "stats");
   if (json_array_size(stats) != kStatCount) return std::nullopt;

   PokemonDetail detail;
   detail.name = readText(json_object_get(root.get(), "name"));
   detail.genus = readText(json_object_get(root.get(), "genus"));
   detail.entryText = readText(json_object_get(root.get(), "entryText"));
   detail.entryGame = readText(json_object_get(root.get(), "entryGame"));
   detail.heightDecimeters = json::readInteger(root.get(), "heightDecimeters");
   detail.weightHectograms = json::readInteger(root.get(), "weightHectograms");
   for (int statIndex = 0; statIndex < kStatCount; ++statIndex) {
      detail.stats[statIndex] = (int)json_integer_value(json_array_get(stats, statIndex));
   }

   size_t abilityIndex;
   json_t *abilityJson;
   json_array_foreach(json_object_get(root.get(), "abilities"), abilityIndex, abilityJson) {
      detail.abilities.push_back(readAbility(abilityJson));
   }
   return detail;
}

std::string serializeText(const LocalizedText &text)
{
   const json::ValuePointer root(packText(text));
   return json::serialize(root.get());
}

std::optional<LocalizedText> parseSavedText(const std::string &savedJson)
{
   const json::ValuePointer root = json::parse(savedJson);
   if (!root) return std::nullopt;
   return readText(root.get());
}

} // namespace api
