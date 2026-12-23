#pragma once

#include <bitset>

#include "api/poochydex_api.h"

namespace ui {

// Which Pokemon are in the list, with the same rules as the web app.
class PokemonFilter {
public:
   static constexpr int kGenerationCount = 9;

   void toggleGeneration(int generationId);
   bool hasGeneration(int generationId) const;

   void toggleForms(api::FormGroup group);
   bool hasForms(api::FormGroup group) const;

   // With no generation marked, all of them are accepted. The forms are only accepted when their
   // group is marked, and never replace their species. The ones in no group are never accepted.
   bool accepts(const api::PokemonSummary &pokemon) const;

private:
   std::bitset<kGenerationCount> generations;
   std::bitset<api::kFormGroupCount> formGroups;
};

} // namespace ui
