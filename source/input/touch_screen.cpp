#include "touch_screen.h"

#include <cmath>

namespace input {

namespace {

// Fingers are never completely still. It is about 2 mm on the screen of the GamePad.
constexpr float kTapTolerance = 20;
// Long enough to hide the noise of a sample, and short enough to notice that the finger stops.
constexpr float kSpeedSmoothingSeconds = 0.04f;
constexpr float kLongestFrameSeconds = 0.25f;
constexpr float kSwipeDistance = 120;
// Horizontal pixels for each vertical one.
constexpr float kSwipeMinimumSlope = 2;

} // namespace

SDL_FRect withMargin(const SDL_FRect &area, float margin)
{
   return {area.x - margin, area.y - margin, area.w + margin * 2, area.h + margin * 2};
}

void TouchScreen::update(const std::optional<SDL_FPoint> &touchedPoint, float elapsedSeconds)
{
   // Nobody knows what the finger did while the HOME menu was open, so that touch does not count.
   const bool hasPaused = elapsedSeconds > kLongestFrameSeconds;
   isIgnored = touchedPoint && (isIgnored || hasPaused);
   wasTouched = isTouched && !hasPaused;
   isTouched = touchedPoint && !isIgnored;

   lastMovement = {0, 0};
   swipedDistance = 0;
   if (!isTouched) return;
   if (wasTouched) {
      move(*touchedPoint, elapsedSeconds);
   } else {
      start(*touchedPoint);
   }
}

void TouchScreen::discard()
{
   isIgnored = isTouched;
   isTouched = false;
}

bool TouchScreen::isStarted(const SDL_FRect &area) const
{
   return isTouched && !wasTouched && hasBegunIn(area);
}

bool TouchScreen::isHeld(const SDL_FRect &area) const
{
   return isTouched && hasBegunIn(area);
}

bool TouchScreen::isPressed(const SDL_FRect &area) const
{
   return isHeld(area) && !hasMoved;
}

bool TouchScreen::isReleased(const SDL_FRect &area) const
{
   return !isTouched && wasTouched && hasBegunIn(area);
}

bool TouchScreen::isTapped(const SDL_FRect &area) const
{
   return isReleased(area) && !hasMoved;
}

bool TouchScreen::isSwipedLeft(const SDL_FRect &area) const
{
   return isHeld(area) && swipedDistance < 0;
}

bool TouchScreen::isSwipedRight(const SDL_FRect &area) const
{
   return isHeld(area) && swipedDistance > 0;
}

const SDL_FPoint &TouchScreen::startPoint() const
{
   return firstPoint;
}

SDL_FPoint TouchScreen::movement() const
{
   return lastMovement;
}

SDL_FPoint TouchScreen::speed() const
{
   return hasMoved ? currentSpeed : SDL_FPoint{0, 0};
}

void TouchScreen::start(const SDL_FPoint &point)
{
   firstPoint = point;
   lastPoint = point;
   currentSpeed = {0, 0};
   hasMoved = false;
   hasSwiped = false;
}

void TouchScreen::move(const SDL_FPoint &point, float elapsedSeconds)
{
   const SDL_FPoint step = {point.x - lastPoint.x, point.y - lastPoint.y};
   lastPoint = point;
   if (elapsedSeconds > 0) {
      const float weight = 1 - std::exp(-elapsedSeconds / kSpeedSmoothingSeconds);
      currentSpeed.x += (step.x / elapsedSeconds - currentSpeed.x) * weight;
      currentSpeed.y += (step.y / elapsedSeconds - currentSpeed.y) * weight;
   }

   const SDL_FPoint distance = {point.x - firstPoint.x, point.y - firstPoint.y};
   if (std::hypot(distance.x, distance.y) > kTapTolerance) hasMoved = true;
   if (hasMoved) lastMovement = step;

   const bool isLongEnough = std::fabs(distance.x) >= kSwipeDistance;
   const bool isHorizontal = std::fabs(distance.x) >= std::fabs(distance.y) * kSwipeMinimumSlope;
   if (!hasSwiped && isLongEnough && isHorizontal) {
      hasSwiped = true;
      swipedDistance = distance.x;
   }
}

bool TouchScreen::hasBegunIn(const SDL_FRect &area) const
{
   return SDL_PointInFRect(&firstPoint, &area);
}

} // namespace input
