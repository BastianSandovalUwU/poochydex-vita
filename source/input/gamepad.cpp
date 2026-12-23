#include "gamepad.h"

#include <algorithm>
#include <iterator>

#include <SDL.h>
#include <psp2/ctrl.h>

#include "gfx/renderer.h"

namespace input {

namespace {

constexpr uint64_t kRepeatDelayMilliseconds = 350;
constexpr uint64_t kRepeatIntervalMilliseconds = 90;

// No screen uses two actions of a button at once: the forms of the detail and the music of the list
// leave it when there is something to try again.
constexpr ActionButtons kActionButtons[] = {
   {Action::MoveUp, SCE_CTRL_UP},
   {Action::MoveDown, SCE_CTRL_DOWN},
   {Action::MoveLeft, SCE_CTRL_LEFT},
   {Action::MoveRight, SCE_CTRL_RIGHT},
   {Action::PreviousPage, SCE_CTRL_LTRIGGER},
   {Action::NextPage, SCE_CTRL_RTRIGGER},
   {Action::PreviousPokemon, SCE_CTRL_LTRIGGER},
   {Action::NextPokemon, SCE_CTRL_RTRIGGER},
   {Action::Open, SCE_CTRL_CROSS},
   {Action::Back, SCE_CTRL_CIRCLE},
   {Action::NextPicture, SCE_CTRL_TRIANGLE},
   {Action::ToggleLanguage, SCE_CTRL_START},
   {Action::ToggleForms, SCE_CTRL_SQUARE},
   {Action::ToggleMusic, SCE_CTRL_SQUARE},
   {Action::PlayCry, SCE_CTRL_SELECT},
   {Action::ChooseGame, SCE_CTRL_DOWN},
   {Action::Retry, SCE_CTRL_SQUARE},
   {Action::OpenFilters, SCE_CTRL_TRIANGLE},
   {Action::MarkFilter, SCE_CTRL_CROSS},
   {Action::ClearFilters, SCE_CTRL_SQUARE},
};

// The stick goes from 0 to 255 in each axis.
constexpr float kStickCenter = 127.5f;
// How far the stick has to be from the center, from 0 to 1. A direction that is already held needs
// less, so that a stick that trembles does not press it again and again.
constexpr float kStickPressDistance = 0.5f;
constexpr float kStickReleaseDistance = 0.35f;

// The touch panel has twice the resolution of the screen.
constexpr float kPanelPointsPerPixel = 2;

ActionSet findStickMovements(const SceCtrlData &controls, const ActionSet &previouslyHeld)
{
   const float right = controls.lx / kStickCenter - 1;
   const float down = controls.ly / kStickCenter - 1;
   const auto isPushed = [&](Action direction, float distance) {
      const bool wasPushed = previouslyHeld.test(static_cast<size_t>(direction));
      return distance > (wasPushed ? kStickReleaseDistance : kStickPressDistance);
   };
   ActionSet movements;
   movements.set(static_cast<size_t>(Action::MoveUp), isPushed(Action::MoveUp, -down));
   movements.set(static_cast<size_t>(Action::MoveDown), isPushed(Action::MoveDown, down));
   movements.set(static_cast<size_t>(Action::MoveLeft), isPushed(Action::MoveLeft, -right));
   movements.set(static_cast<size_t>(Action::MoveRight), isPushed(Action::MoveRight, right));
   return movements;
}

} // namespace

Gamepad::Gamepad()
{
   // Without it, the stick always seems to be in the center.
   sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
   sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
}

void Gamepad::update(float elapsedSeconds)
{
   touches.update(readTouchedPoint(), elapsedSeconds);

   ActionSet heldActions = lastHeldActions;
   SceCtrlData controls = {};
   if (sceCtrlPeekBufferPositive(0, &controls, 1) > 0) {
      heldActions = findActions(kActionButtons, controls.buttons) |
                    findStickMovements(controls, lastHeldActions);
   }
   const ActionSet pressedActions = heldActions & ~lastHeldActions;
   lastHeldActions = heldActions;
   updateStates(pressedActions, heldActions);
}

// Follows only one finger. When it lifts, another one that is still on the screen starts a new
// touch, instead of moving this one to its position.
std::optional<SDL_FPoint> Gamepad::readTouchedPoint()
{
   SceTouchData panel = {};
   if (sceTouchPeek(SCE_TOUCH_PORT_FRONT, &panel, 1) < 0) panel.reportNum = 0;
   const SceTouchReport *firstReport = std::begin(panel.report);
   const SceTouchReport *lastReport = firstReport + panel.reportNum;
   const SceTouchReport *report = firstReport;
   if (followedFinger) {
      report = std::find_if(firstReport, lastReport, [this](const SceTouchReport &candidate) {
         return candidate.id == *followedFinger;
      });
   }
   if (report == lastReport) {
      followedFinger.reset();
      return std::nullopt;
   }
   followedFinger = report->id;
   return gfx::positionOfPixel(report->x / kPanelPointsPerPixel,
                               report->y / kPanelPointsPerPixel);
}

void Gamepad::updateStates(const ActionSet &pressedActions, const ActionSet &heldActions)
{
   const uint64_t currentMilliseconds = SDL_GetTicks64();
   for (size_t actionIndex = 0; actionIndex < std::size(states); ++actionIndex) {
      ActionState &state = states[actionIndex];
      state.isPressed = pressedActions.test(actionIndex);
      state.isHeld = heldActions.test(actionIndex);
      state.isRepeated = !state.isPressed && state.isHeld &&
                         currentMilliseconds >= state.nextRepeatMilliseconds;
      if (state.isPressed) {
         state.nextRepeatMilliseconds = currentMilliseconds + kRepeatDelayMilliseconds;
      } else if (state.isRepeated) {
         state.nextRepeatMilliseconds = currentMilliseconds + kRepeatIntervalMilliseconds;
      }
   }
}

bool Gamepad::isPressed(Action action) const
{
   return stateOf(action).isPressed;
}

bool Gamepad::isPressedOrRepeated(Action action) const
{
   const ActionState &state = stateOf(action);
   return state.isPressed || state.isRepeated;
}

bool Gamepad::isHeld(Action action) const
{
   return stateOf(action).isHeld;
}

void Gamepad::press(Action action)
{
   stateOf(action).isPressed = true;
}

const TouchScreen &Gamepad::touchScreen() const
{
   return touches;
}

void Gamepad::discardTouch()
{
   touches.discard();
}

Gamepad::ActionState &Gamepad::stateOf(Action action)
{
   return states[static_cast<int>(action)];
}

const Gamepad::ActionState &Gamepad::stateOf(Action action) const
{
   return states[static_cast<int>(action)];
}

} // namespace input
