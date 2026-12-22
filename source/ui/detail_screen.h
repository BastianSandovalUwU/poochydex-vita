#pragma once

#include <string>

#include "api/detail_loader.h"
#include "api/evolution_loader.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "ui/detail_view.h"
#include "ui/evolution_panel.h"
#include "ui/pokemon_selection.h"
#include "ui/settings.h"
#include "ui/touch_buttons.h"

namespace ui {

// Everything about the selected Pokemon, on the GamePad.
class DetailScreen {
public:
   DetailScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
                TouchButtons &screenButtons, const Settings &userSettings,
                api::DetailLoader &pokemonDetailLoader,
                api::EvolutionLoader &evolutionFamilyLoader, PokemonSelection &pokemonSelection);

   // Shows the selected Pokemon.
   void open();

   void update(input::Gamepad &gamepad);
   void draw();

   bool isShiny() const;

   // While they are open, going back only closes them.
   bool hasOpenEvolutions() const;

private:
   void showSelected();
   void updateEvolutions(input::Gamepad &gamepad);
   void handleTouch(input::Gamepad &gamepad);
   void requestDetails();
   void preloadNeighborModels();

   gfx::TextureLoader &textureLoader;
   api::DetailLoader &detailLoader;
   api::EvolutionLoader &evolutionLoader;
   PokemonSelection &selection;
   DetailView view;
   EvolutionPanel evolutionPanel;

   std::string requestedName;
   bool hasShinyModel = false;
   bool isEvolutionPanelOpen = false;
};

} // namespace ui
