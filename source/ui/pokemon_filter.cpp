#include "pokemon_filter.h"

namespace ui {

void PokemonFilter::toggleGeneration(int generationId)
{
   generations.flip(generationId - 1);
}

bool PokemonFilter::hasGeneration(int generationId) const
{
   return generationId >= 1 && generationId <= kGenerationCount && generations[generationId - 1];
}

void PokemonFilter::toggleForms(api::FormGroup group)
{
   formGroups.flip(static_cast<size_t>(group));
}

bool PokemonFilter::hasForms(api::FormGroup group) const
{
   return formGroups[static_cast<size_t>(group)];
}

bool PokemonFilter::accepts(const api::PokemonSummary &pokemon) const
{
   const bool isGenerationAccepted = generations.none() || hasGeneration(pokemon.generationId);
   if (!pokemon.isForm) return isGenerationAccepted;
   return isGenerationAccepted && pokemon.formGroup && hasForms(*pokemon.formGroup);
}

} // namespace ui
