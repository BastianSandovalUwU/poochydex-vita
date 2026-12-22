#pragma once

#include <optional>
#include <string>
#include <vector>

namespace api {

// What a Pokemon needs to evolve. Only what is always needed: when it has several ways, like the
// 63 of Milcery, it does not have what changes from one to another.
struct EvolutionMethod {
   // Names used by PokeAPI: "level-up", "use-item", "trade"...
   std::string trigger;
   // All the ones that work. It has to be used or held, depending on the trigger.
   std::vector<std::string> items;
   std::string move;
   std::string moveType;
   std::string partySpecies;
   std::string partyType;
   std::string tradeSpecies;
   std::string timeOfDay;
   // Only when the most common form does not evolve, like "meowth-galar".
   std::string requiredForm;
   int level = 0;
   int stepCount = 0;
   int moveCount = 0;
   int lostHealth = 0;
   // One of the genders of PokeAPI, or zero.
   int gender = 0;
   // Positive when the attack has to be higher than the defense, and zero when equal.
   std::optional<int> attackComparison;
   bool needsFriendship = false;
   bool needsRain = false;
   bool needsUpsideDownConsole = false;
   bool needsMultiplayer = false;
   bool isRandom = false;
};

constexpr int kFemaleGender = 1;
constexpr int kMaleGender = 2;

struct EvolutionMember {
   // The one of the species in the Pokedex.
   int number = 0;
   // Position in the family of the one it evolves from, or -1 when it does not come from another.
   int parentIndex = -1;
   std::optional<EvolutionMethod> method;
};

// Each one is after the one it evolves from.
using EvolutionFamily = std::vector<EvolutionMember>;

} // namespace api
