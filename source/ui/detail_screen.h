#pragma once

#include <string>

#include "api/detail_loader.h"
#include "api/evolution_loader.h"
#include "audio/speaker.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "ui/cry_button.h"
#include "ui/cry_player.h"
#include "ui/detail_view.h"
#include "ui/evolution_panel.h"
#include "ui/forms_panel.h"
#include "ui/pokemon_pictures.h"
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
                api::EvolutionLoader &evolutionFamilyLoader, PokemonSelection &pokemonSelection,
                audio::Speaker &appSpeaker);

   // Shows the selected Pokemon and plays its cry.
   void open();

   // Nothing is heard outside the detail.
   void close();

   void update(input::Gamepad &gamepad);
   void draw();

   // It stays when the Pokemon changes, also for the ones that do not have it.
   PictureKind chosenPicture() const;

   // While there is one, going back only closes it.
   bool hasOpenPanel() const;

private:
   // What covers the panels of the detail.
   enum class Panel {
      None,
      Evolutions,
      Forms,
   };

   void showSelected();
   void openPanel(Panel panel);
   void updatePanel(input::Gamepad &gamepad);
   void retryFailures();
   bool hasFailure() const;
   bool hasForms() const;
   bool canToggleForms() const;
   std::vector<Control> availableControls() const;
   void handleTouch(input::Gamepad &gamepad);
   void updateCry(const input::Gamepad &gamepad);
   void requestDetails();
   void preloadNeighborPictures();

   gfx::TextureLoader &textureLoader;
   api::DetailLoader &detailLoader;
   api::EvolutionLoader &evolutionLoader;
   PokemonSelection &selection;
   DetailView view;
   EvolutionPanel evolutionPanel;
   FormsPanel formsPanel;
   CryButton cryButton;
   CryPlayer cryPlayer;

   std::string requestedName;
   PictureKind pictureKind = PictureKind::Home;
   Panel shownPanel = Panel::None;
};

} // namespace ui
