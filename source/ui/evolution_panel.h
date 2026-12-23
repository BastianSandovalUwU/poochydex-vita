#pragma once

#include <array>
#include <vector>

#include "api/evolution_loader.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "ui/loading_spinner.h"
#include "ui/pokemon_selection.h"
#include "ui/settings.h"
#include "ui/touch_buttons.h"

namespace ui {

// The evolution family of the selected Pokemon, in the place of the panels of the detail. Each
// column has the ones that evolve from the previous one.
class EvolutionPanel {
public:
   EvolutionPanel(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
                  TouchButtons &screenButtons, const Settings &userSettings,
                  api::EvolutionLoader &evolutionFamilyLoader,
                  const PokemonSelection &pokemonSelection);

   // Call it when the selected Pokemon changes, too.
   void open();

   // Moves between the members of the family. Tapping one is the same as pressing A on it.
   void update(input::Gamepad &gamepad);
   void draw();

   // The number of the member that A opens.
   int focusedNumber() const;

private:
   static constexpr int kCellSizeCount = 3;

   struct Cell {
      const api::PokemonSummary *pokemon;
      const api::EvolutionMethod *method;
      SDL_FRect area;
      int sizeIndex;
      bool hasArrow;
   };

   const api::EvolutionFamily *family() const;
   std::vector<Cell> arrangeCells() const;
   void moveFocus(const std::vector<Cell> &cells, float horizontalStep, float verticalStep);
   void drawFamily(const std::vector<Cell> &cells);
   void drawCell(const Cell &cell);
   void drawNameBelowIcon(const api::PokemonSummary &pokemon, const SDL_FRect &area);
   void drawNameBesideIcon(const api::PokemonSummary &pokemon, const SDL_FRect &area);

   gfx::Renderer &renderer;
   gfx::TextureLoader &textureLoader;
   TouchButtons &touchButtons;
   const Settings &settings;
   api::EvolutionLoader &evolutionLoader;
   const PokemonSelection &selection;
   LoadingSpinner loadingSpinner;
   gfx::TexturePointer panelBackground;
   std::array<gfx::TexturePointer, kCellSizeCount> cellBackgrounds;

   int focused = 0;
};

} // namespace ui
