#pragma once

#include "api/pokemon_catalog.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "input/gamepad.h"
#include "ui/loading_spinner.h"
#include "ui/pokemon_card.h"
#include "ui/pokemon_selection.h"
#include "ui/row_scroll.h"
#include "ui/settings.h"
#include "ui/touch_buttons.h"

namespace ui {

// Grid with every Pokemon, browsed with the buttons or the touchscreen.
class ListScreen {
public:
   ListScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &iconLoader,
              TouchButtons &screenButtons, const Settings &userSettings,
              api::PokemonCatalog &pokemonCatalog, PokemonSelection &pokemonSelection);

   // Shows the selected Pokemon at once, without the scroll animation.
   void open();

   // When a card is tapped, it is selected and the button that opens it is pressed.
   void update(input::Gamepad &gamepad, float elapsedSeconds);
   void draw();

   // Whether the last download of the list failed.
   bool canRetry() const;

private:
   void handleNavigation(const input::Gamepad &gamepad);
   void movePage(int pageCount);
   bool handleTouch(input::Gamepad &gamepad);
   void dragList(float distance);
   void tapCard(const SDL_FPoint &point, input::Gamepad &gamepad);
   void selectVisibleRow();

   int rowCount() const;
   int selectedRow() const;
   SDL_FRect scrollBarThumb() const;

   void drawEmptyState();
   void drawGrid();
   void drawRow(int row, float top);
   void requestIcons(int row);
   void drawScrollBar();
   void drawHeader();
   float drawStatus();
   void drawFooter();

   gfx::Renderer &renderer;
   gfx::TextureLoader &textureLoader;
   TouchButtons &touchButtons;
   const Settings &settings;
   api::PokemonCatalog &catalog;
   PokemonSelection &selection;
   PokemonCard pokemonCard;
   LoadingSpinner loadingSpinner;

   RowScroll scroll;
   bool isScrollBarHeld = false;
   bool isStoppingScroll = false;
};

} // namespace ui
