#pragma once

#include <cstdint>
#include <optional>

#include <psp2/touch.h>

#include "input/actions.h"
#include "input/touch_screen.h"

namespace input {

// The buttons, the left stick, and the front touch panel. The rear one is not used, because it is
// touched just by holding the console.
class Gamepad {
public:
   Gamepad();

   // Call it once per frame, before asking for actions.
   void update(float elapsedSeconds);

   // True on the frame the button goes down.
   bool isPressed(Action action) const;

   // Also true at regular intervals while the button is held.
   bool isPressedOrRepeated(Action action) const;

   // True on every frame until the button goes up.
   bool isHeld(Action action) const;

   // As if its button went down on this frame, for what is touched on the screen.
   void press(Action action);

   const TouchScreen &touchScreen() const;
   void discardTouch();

private:
   struct ActionState {
      bool isPressed = false;
      bool isRepeated = false;
      bool isHeld = false;
      uint64_t nextRepeatMilliseconds = 0;
   };

   std::optional<SDL_FPoint> readTouchedPoint();
   void updateStates(const ActionSet &pressedActions, const ActionSet &heldActions);
   ActionState &stateOf(Action action);
   const ActionState &stateOf(Action action) const;

   ActionState states[static_cast<int>(Action::Count)];
   ActionSet lastHeldActions;
   // Empty when nothing touches the screen.
   std::optional<SceUInt8> followedFinger;
   TouchScreen touches;
};

} // namespace input
