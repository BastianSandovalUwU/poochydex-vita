#pragma once

#include <array>
#include <string>
#include <vector>

#include "api/detail_loader.h"
#include "gfx/renderer.h"
#include "input/gamepad.h"
#include "ui/loading_spinner.h"
#include "ui/pokemon_selection.h"
#include "ui/settings.h"
#include "ui/touch_buttons.h"

namespace ui {

// The games whose Pokedex has the selected Pokemon, in the place of the panels of the detail. The
// entry of the chosen one is below them.
class GamesPanel {
public:
   GamesPanel(gfx::Renderer &targetRenderer, TouchButtons &screenButtons,
              const Settings &userSettings, const api::DetailLoader &pokemonDetailLoader,
              const PokemonSelection &pokemonSelection);

   // Moving to a game, or tapping it, is enough to choose it.
   void update(const input::Gamepad &gamepad, std::string &chosenGame);
   void draw(const std::string &chosenGame);

private:
   static constexpr int kGridCount = 3;

   struct Cell {
      const api::PokedexEntry *entry;
      SDL_FRect area;
   };

   const api::PokemonDetail *detail() const;
   std::vector<Cell> arrangeCells() const;
   void drawGames(const std::string &chosenGame);
   void drawCell(const Cell &cell, int gridIndex, bool isChosen);

   gfx::Renderer &renderer;
   TouchButtons &touchButtons;
   const Settings &settings;
   const api::DetailLoader &detailLoader;
   const PokemonSelection &selection;
   LoadingSpinner loadingSpinner;
   gfx::TexturePointer panelBackground;
   std::array<gfx::TexturePointer, kGridCount> cellBackgrounds;
};

} // namespace ui
