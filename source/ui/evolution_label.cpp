#include "evolution_label.h"

#include <cctype>
#include <optional>
#include <vector>

#include "api/poochydex_api.h"
#include "localization/names.h"
#include "localization/texts.h"

namespace ui {

using localization::Language;
using localization::Text;

namespace {

constexpr const char *kValueMark = "{}";
constexpr size_t kValueMarkLength = 2;
constexpr const char *kPartSeparator = ", ";
constexpr const char *kWhiteStripedForm = "-white-striped";

struct IdentifiedText {
   const char *identifier;
   Text text;
};

constexpr IdentifiedText kTimes[] = {
   {"day", texts::evolution::kDay},
   {"night", texts::evolution::kNight},
   {"dusk", texts::evolution::kDusk},
   {"full-moon", texts::evolution::kFullMoon},
};

// Each one belongs to a single Pokemon.
constexpr IdentifiedText kSpecialTriggers[] = {
   {"take-damage", texts::evolution::kTakeDamage},
   {"recoil-damage", texts::evolution::kRecoil},
   {"spin", texts::evolution::kSpin},
   {"shed", texts::evolution::kShed},
   {"three-critical-hits", texts::evolution::kCriticalHits},
   {"three-defeated-bisharp", texts::evolution::kDefeatedBisharp},
   {"gimmighoul-coins", texts::evolution::kGimmighoulCoins},
   {"meltan-candies", texts::evolution::kMeltanCandies},
};

template <size_t kTextCount>
const Text *findText(const IdentifiedText (&entries)[kTextCount], const std::string &identifier)
{
   for (const IdentifiedText &entry : entries) {
      if (identifier == entry.identifier) return &entry.text;
   }
   return nullptr;
}

// Replaces the first mark.
std::string fill(std::string pattern, const std::string &value)
{
   const size_t markStart = pattern.find(kValueMark);
   if (markStart != std::string::npos) pattern.replace(markStart, kValueMarkLength, value);
   return pattern;
}

std::string speciesName(const std::string &identifier, Language language)
{
   return localization::pokemonName(identifier).in(language);
}

// PokeAPI has the types in lower case.
std::string nameOfType(std::string type, Language language)
{
   if (!type.empty()) type.front() = (char)std::toupper((unsigned char)type.front());
   return localization::typeName(type, language);
}

std::string joinItems(const std::vector<std::string> &items, Language language)
{
   std::string joinedItems;
   for (const std::string &item : items) {
      if (!joinedItems.empty()) joinedItems += texts::evolution::kItemSeparator.in(language);
      joinedItems += localization::itemName(item, language);
   }
   return joinedItems;
}

std::string describeLevelUp(const api::EvolutionMethod &method, Language language)
{
   using namespace texts::evolution;
   if (method.level > 0) return fill(kLevel.in(language), std::to_string(method.level));
   if (method.needsFriendship) return kFriendship.in(language);
   if (method.stepCount > 0) return fill(kSteps.in(language), std::to_string(method.stepCount));
   return kLevelUp.in(language);
}

std::string describeTrigger(const api::EvolutionMethod &method, Language language)
{
   using namespace texts::evolution;
   if (method.trigger == "level-up" || method.trigger == "in-battle-level-up") {
      return describeLevelUp(method, language);
   }
   if (method.trigger == "use-item") return joinItems(method.items, language);
   if (method.trigger == "trade") {
      if (method.tradeSpecies.empty()) return kTrade.in(language);
      return fill(kTradeFor.in(language), speciesName(method.tradeSpecies, language));
   }
   if (method.moveCount > 0) {
      const std::string text = fill(kUseMove.in(language),
                                    localization::moveName(method.move, language));
      return fill(text, std::to_string(method.moveCount));
   }
   const Text *specialText = findText(kSpecialTriggers, method.trigger);
   if (!specialText) return kSpecial.in(language);
   return fill(specialText->in(language), std::to_string(method.lostHealth));
}

std::string describeForm(const std::string &form, Language language)
{
   const std::optional<api::FormGroup> group = api::findFormGroup(form);
   if (group) {
      const Text &label = texts::kFormLabels[static_cast<int>(*group)];
      return fill(texts::evolution::kForm.in(language), label.in(language));
   }
   const bool isWhiteStriped = form.find(kWhiteStripedForm) != std::string::npos;
   return isWhiteStriped ? texts::evolution::kWhiteStripedForm.in(language) : "";
}

const Text &describeComparison(int attackComparison)
{
   if (attackComparison > 0) return texts::evolution::kHigherAttack;
   return attackComparison < 0 ? texts::evolution::kLowerAttack : texts::evolution::kEqualAttack;
}

} // namespace

std::string describeEvolution(const api::EvolutionMethod &method, Language language)
{
   using namespace texts::evolution;
   std::string description = describeTrigger(method, language);
   const auto add = [&](const std::string &part) {
      if (!part.empty()) description += kPartSeparator + part;
   };

   const bool isHeld = method.trigger == "level-up" || method.trigger == "trade";
   if (!method.items.empty() && isHeld) {
      description += " " + fill(kHolding.in(language), joinItems(method.items, language));
   }
   if (!method.move.empty() && method.moveCount == 0) {
      description +=
         " " + fill(kKnowingMove.in(language), localization::moveName(method.move, language));
   }
   if (!method.moveType.empty()) {
      add(fill(kKnowingMoveType.in(language), nameOfType(method.moveType, language)));
   }
   if (!method.partySpecies.empty()) {
      add(fill(kWithSpecies.in(language), speciesName(method.partySpecies, language)));
   }
   if (!method.partyType.empty()) {
      add(fill(kWithType.in(language), nameOfType(method.partyType, language)));
   }
   if (method.attackComparison) add(describeComparison(*method.attackComparison).in(language));
   const Text *time = findText(kTimes, method.timeOfDay);
   if (time) add(time->in(language));
   if (method.gender == api::kFemaleGender) add(kFemale.in(language));
   if (method.gender == api::kMaleGender) add(kMale.in(language));
   if (method.needsRain) add(kRain.in(language));
   if (method.needsUpsideDownConsole) add(kUpsideDown.in(language));
   if (method.needsMultiplayer) add(kMultiplayer.in(language));
   if (method.trigger == "in-battle-level-up") add(kInBattle.in(language));
   if (method.isRandom) add(kRandom.in(language));
   add(describeForm(method.requiredForm, language));
   return description;
}

} // namespace ui
