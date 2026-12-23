#pragma once

#include <bitset>
#include <cstdint>

namespace input {

enum class Action {
   MoveUp,
   MoveDown,
   MoveLeft,
   MoveRight,
   PreviousPage,
   NextPage,
   PreviousPokemon,
   NextPokemon,
   Open,
   Back,
   NextPicture,
   ToggleForms,
   PlayCry,
   ChooseGame,
   ToggleLanguage,
   ToggleMusic,
   Retry,
   OpenFilters,
   MarkFilter,
   ClearFilters,
   Count,
};

using ActionSet = std::bitset<static_cast<size_t>(Action::Count)>;

struct ActionButtons {
   Action action;
   uint32_t buttons;
};

// What the buttons that are down do, according to the table of their controller.
template <size_t kEntryCount>
ActionSet findActions(const ActionButtons (&table)[kEntryCount], uint32_t buttons)
{
   ActionSet actions;
   for (const ActionButtons &entry : table) {
      if (buttons & entry.buttons) actions.set(static_cast<size_t>(entry.action));
   }
   return actions;
}

} // namespace input
