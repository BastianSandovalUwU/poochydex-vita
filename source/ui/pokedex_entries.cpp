#include "pokedex_entries.h"

namespace ui {

using localization::Language;

std::vector<const api::PokedexEntry *> findEntries(const api::PokemonDetail &detail,
                                                   Language language)
{
   const bool isSpanish = language == Language::Spanish;
   std::vector<const api::PokedexEntry *> entries;
   for (const api::PokedexEntry &entry : detail.entries) {
      const std::string &text = isSpanish ? entry.text.spanish : entry.text.english;
      if (!text.empty()) entries.push_back(&entry);
   }
   // PokeAPI may take a while to translate new Pokemon.
   return entries.empty() && isSpanish ? findEntries(detail, Language::English) : entries;
}

const api::PokedexEntry *findShownEntry(const api::PokemonDetail &detail, Language language,
                                        const std::string &chosenGame)
{
   const std::vector<const api::PokedexEntry *> entries = findEntries(detail, language);
   for (const api::PokedexEntry *entry : entries) {
      if (entry->game == chosenGame) return entry;
   }
   return entries.empty() ? nullptr : entries.back();
}

} // namespace ui
