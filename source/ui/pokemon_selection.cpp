#include "pokemon_selection.h"

#include <algorithm>

namespace ui {

namespace {

// When it is no longer in the list, returns the position of its species or of the next one.
int findPosition(const std::vector<api::PokemonSummary> &pokemonList,
                 const api::PokemonSummary &wantedPokemon)
{
   const auto isBefore = [](const api::PokemonSummary &first, const api::PokemonSummary &second) {
      return first.number < second.number;
   };
   const auto isWanted = [&](const api::PokemonSummary &pokemon) {
      return pokemon.pokeApiName == wantedPokemon.pokeApiName;
   };
   const auto [speciesStart, speciesEnd] =
      std::equal_range(pokemonList.begin(), pokemonList.end(), wantedPokemon, isBefore);
   const auto found = std::find_if(speciesStart, speciesEnd, isWanted);
   return (int)((found == speciesEnd ? speciesStart : found) - pokemonList.begin());
}

} // namespace

void PokemonSelection::replaceList(std::vector<api::PokemonSummary> newList)
{
   if (isLoaded()) chosenPosition = findPosition(newList, allPokemon[chosenPosition]);
   allPokemon = std::move(newList);
   chosenPosition = std::clamp(chosenPosition, 0, std::max((int)allPokemon.size() - 1, 0));
   applyFilter();
}

void PokemonSelection::setFilter(const PokemonFilter &newFilter)
{
   currentFilter = newFilter;
   applyFilter();
}

const PokemonFilter &PokemonSelection::filter() const
{
   return currentFilter;
}

void PokemonSelection::select(int pokemonIndex)
{
   selectedIndex = std::clamp(pokemonIndex, 0, count() - 1);
   chosenPosition = visiblePositions[selectedIndex];
}

void PokemonSelection::selectSpecies(int number)
{
   const api::PokemonSummary *pokemon = species(number);
   if (!pokemon) return;
   chosenPosition = (int)(pokemon - allPokemon.data());
   if (!currentFilter.accepts(*pokemon)) currentFilter = {};
   applyFilter();
}

const api::PokemonSummary *PokemonSelection::species(int number) const
{
   // The forms come after their species.
   const auto pokemon = std::lower_bound(allPokemon.begin(), allPokemon.end(), number,
                                         [](const api::PokemonSummary &entry, int wantedNumber) {
                                            return entry.number < wantedNumber;
                                         });
   return pokemon != allPokemon.end() && pokemon->number == number ? &*pokemon : nullptr;
}

bool PokemonSelection::isLoaded() const
{
   return !allPokemon.empty();
}

bool PokemonSelection::hasForms() const
{
   return std::any_of(allPokemon.begin(), allPokemon.end(),
                      [](const api::PokemonSummary &pokemon) { return pokemon.formGroup; });
}

bool PokemonSelection::isEmpty() const
{
   return visiblePositions.empty();
}

int PokemonSelection::count() const
{
   return (int)visiblePositions.size();
}

int PokemonSelection::index() const
{
   return selectedIndex;
}

const api::PokemonSummary &PokemonSelection::at(int pokemonIndex) const
{
   return allPokemon[visiblePositions[pokemonIndex]];
}

const api::PokemonSummary &PokemonSelection::selected() const
{
   return at(selectedIndex);
}

const api::PokemonSummary *PokemonSelection::neighbor(int distance) const
{
   const int neighborIndex = selectedIndex + distance;
   if (neighborIndex < 0 || neighborIndex >= count()) return nullptr;
   return &at(neighborIndex);
}

void PokemonSelection::applyFilter()
{
   visiblePositions.clear();
   for (int position = 0; position < (int)allPokemon.size(); ++position) {
      if (currentFilter.accepts(allPokemon[position])) visiblePositions.push_back(position);
   }
   selectedIndex = closestIndexTo(chosenPosition);
}

int PokemonSelection::closestIndexTo(int position) const
{
   const auto next = std::lower_bound(visiblePositions.begin(), visiblePositions.end(), position);
   const int nextIndex = (int)(next - visiblePositions.begin());
   if (nextIndex == 0) return 0;
   if (nextIndex == count()) return count() - 1;

   const int previousIndex = nextIndex - 1;
   const bool isNextCloser = *next - position < position - visiblePositions[previousIndex];
   return isNextCloser ? nextIndex : previousIndex;
}

} // namespace ui
