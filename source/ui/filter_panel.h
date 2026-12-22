#pragma once

#include "api/pokemon_catalog.h"
#include "gfx/renderer.h"
#include "input/gamepad.h"
#include "ui/pokemon_selection.h"
#include "ui/settings.h"
#include "ui/touch_buttons.h"

namespace ui {

// Panel over the list, with a button for each filter. The list changes as soon as one is marked.
class FilterPanel {
public:
   FilterPanel(gfx::Renderer &targetRenderer, TouchButtons &screenButtons,
               const Settings &userSettings, const api::PokemonCatalog &pokemonCatalog,
               PokemonSelection &pokemonSelection);

   // When something outside the panel is tapped, the button that closes it is pressed.
   void update(input::Gamepad &gamepad);
   void draw();

private:
   void moveFocus(const input::Gamepad &gamepad);
   void handleTouch(input::Gamepad &gamepad);
   void toggleFocusedButton();

   void drawFocus(const SDL_FRect &buttonArea);
   void drawGenerationButton(int generationId, const SDL_Rect &area);
   void drawFormButton(api::FormGroup group, const SDL_Rect &area);
   void drawButton(const std::string &label, const SDL_Rect &area, SDL_Color color,
                   SDL_Color textColor);

   gfx::Renderer &renderer;
   TouchButtons &touchButtons;
   const Settings &settings;
   const api::PokemonCatalog &catalog;
   PokemonSelection &selection;
   gfx::TexturePointer panelBackground;
   gfx::TexturePointer buttonBackground;
   gfx::TexturePointer focusBackground;
   int focusedButton = 0;
};

} // namespace ui
