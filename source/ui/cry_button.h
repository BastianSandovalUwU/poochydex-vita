#pragma once

#include "gfx/renderer.h"
#include "input/gamepad.h"
#include "ui/cry_player.h"
#include "ui/settings.h"
#include "ui/touch_buttons.h"

namespace ui {

// The round button that plays the cries, between the height and the weight of the card.
class CryButton {
public:
   CryButton(gfx::Renderer &targetRenderer, const TouchButtons &screenButtons,
             const Settings &userSettings);

   // Tapping it is the same as pressing its button.
   void update(input::Gamepad &gamepad);

   bool isTapped(const input::Gamepad &gamepad) const;

   // Below the button goes its control, or which cry is playing.
   void draw(const CryPlayer &player, const Control &control);

private:
   void drawIcon(CryPlayer::State state);
   void drawLabel(const char *label, SDL_Color color);

   gfx::Renderer &renderer;
   const TouchButtons &touchButtons;
   const Settings &settings;
   gfx::TexturePointer circle;
   gfx::TexturePointer speakerIcon;
   bool isTouched = false;
};

} // namespace ui
