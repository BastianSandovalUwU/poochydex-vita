#pragma once

#include "api/detail_loader.h"
#include "api/evolution_loader.h"
#include "api/pokemon_catalog.h"
#include "audio/speaker.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "ui/detail_screen.h"
#include "ui/filter_panel.h"
#include "ui/list_screen.h"
#include "ui/pokemon_selection.h"
#include "ui/settings.h"
#include "ui/touch_buttons.h"

namespace ui {

// Has all the screens and decides which one is open.
class App {
public:
   App(gfx::Renderer &renderer, gfx::TextureLoader &textures);

   void update(input::Gamepad &gamepad, float elapsedSeconds);
   void draw();

   // Loads again what failed, as if the user asked for it.
   void retry(input::Gamepad &gamepad);

private:
   enum class View {
      List,
      Filters,
      Detail,
   };

   void updateList(input::Gamepad &gamepad, float elapsedSeconds);
   void updateFilters(input::Gamepad &gamepad);
   void updateDetail(input::Gamepad &gamepad);

   Settings settings;
   audio::Speaker speaker;
   api::PokemonCatalog catalog;
   api::DetailLoader detailLoader;
   api::EvolutionLoader evolutionLoader;
   PokemonSelection selection;
   TouchButtons touchButtons;
   ListScreen listScreen;
   FilterPanel filterPanel;
   DetailScreen detailScreen;
   View openView = View::List;
};

} // namespace ui
