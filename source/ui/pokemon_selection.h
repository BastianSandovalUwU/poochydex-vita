#pragma once

#include <string>
#include <vector>

#include "api/poochydex_api.h"
#include "ui/pokemon_filter.h"

namespace ui {

// The Pokemon that pass the filter and the selected one, shared by all the screens. When the list
// or the filter changes, the selected one is the closest to the last one that the user chose.
class PokemonSelection {
public:
   // The new list must be sorted by number.
   void replaceList(std::vector<api::PokemonSummary> newList);

   void setFilter(const PokemonFilter &newFilter);
   const PokemonFilter &filter() const;

   // Beyond the ends of the list it selects the first or the last one.
   void select(int pokemonIndex);

   // Selects the common form of the species. When the filter hides it, the filter is removed.
   void selectSpecies(int number);

   // Shows a form of the selected Pokemon, even when the filter hides it. In that case, the list
   // keeps its species selected.
   void selectForm(const std::string &pokeApiName);

   // Leaves a form that the filter hides.
   void returnToList();

   // The species and its alternate forms. Does not depend on the filter.
   std::vector<const api::PokemonSummary *> formsOf(int number) const;

   // Returns nullptr when it is not in the list. Does not depend on the filter.
   const api::PokemonSummary *species(int number) const;

   // False until the list arrives.
   bool isLoaded() const;

   // They arrive after the rest of the list. Does not depend on the filter.
   bool hasForms() const;

   // Also true when no Pokemon passes the filter.
   bool isEmpty() const;

   int count() const;
   // The position in the list, which is the one of the species for a form that is not there.
   int index() const;
   const api::PokemonSummary &at(int pokemonIndex) const;
   const api::PokemonSummary &selected() const;

   // Returns nullptr when the list ends before that distance from the selected one.
   const api::PokemonSummary *neighbor(int distance) const;

private:
   void applyFilter();
   int closestIndexTo(int position) const;

   PokemonFilter currentFilter;
   std::vector<api::PokemonSummary> allPokemon;
   // Positions in allPokemon of the ones that pass the filter.
   std::vector<int> visiblePositions;
   int selectedIndex = 0;
   // Position in allPokemon, even if the filter hides it now.
   int chosenPosition = 0;
   // The chosen one is a form that the filter hides.
   bool isOutsideList = false;
};

} // namespace ui
