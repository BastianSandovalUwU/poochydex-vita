#pragma once

#include <array>
#include <string>
#include <vector>

#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "ui/pokemon_selection.h"
#include "ui/settings.h"

namespace ui {

// The species of the selected Pokemon and its alternate forms, in the place of the panels of the
// detail.
class FormsPanel {
public:
   FormsPanel(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
              const Settings &userSettings, const PokemonSelection &pokemonSelection);

   // Call it when the selected Pokemon changes, too.
   void open();

   // Moves between the forms. Tapping one is the same as pressing A on it.
   void update(input::Gamepad &gamepad);
   void draw();

   // The name in PokeAPI of the form that A opens.
   const std::string &focusedName() const;

private:
   static constexpr int kGridCount = 6;

   struct Cell {
      const api::PokemonSummary *pokemon;
      SDL_FRect area;
   };

   std::vector<Cell> arrangeCells() const;
   void moveFocus(const std::vector<Cell> &cells, int horizontalStep, int verticalStep);
   void drawCell(const Cell &cell, int gridIndex);
   void drawPicture(const api::PokemonSummary &pokemon, const SDL_FRect &area);

   gfx::Renderer &renderer;
   gfx::TextureLoader &textureLoader;
   const Settings &settings;
   const PokemonSelection &selection;
   gfx::TexturePointer panelBackground;
   std::array<gfx::TexturePointer, kGridCount> cellBackgrounds;

   std::string focused;
};

} // namespace ui
