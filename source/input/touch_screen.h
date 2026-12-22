#pragma once

#include <optional>

#include <SDL.h>

namespace input {

// The area and what surrounds it, for what is too small for a finger.
SDL_FRect withMargin(const SDL_FRect &area, float margin);

// Turns what a finger or the stylus does on the GamePad into gestures. The positions are the ones
// of gfx::Renderer. Each touch belongs to the area where it began, wherever it goes afterwards.
class TouchScreen {
public:
   // Call it once per frame. The point is empty when nothing touches the screen.
   void update(const std::optional<SDL_FPoint> &touchedPoint, float elapsedSeconds);

   // Forgets the current touch: nothing else happens until the finger lifts and touches again.
   void discard();

   // True on the first frame of the touch.
   bool isStarted(const SDL_FRect &area) const;

   // True until the finger lifts.
   bool isHeld(const SDL_FRect &area) const;

   // The same, but only while the finger has not moved.
   bool isPressed(const SDL_FRect &area) const;

   // True on the frame in which the finger lifts.
   bool isReleased(const SDL_FRect &area) const;

   // The same, but only when the finger has not moved.
   bool isTapped(const SDL_FRect &area) const;

   // True once per touch, as soon as it is clear that the finger is moving to that side.
   bool isSwipedLeft(const SDL_FRect &area) const;
   bool isSwipedRight(const SDL_FRect &area) const;

   // Where the last touch began.
   const SDL_FPoint &startPoint() const;

   // Since the previous frame. It is zero while the touch can still be a tap.
   SDL_FPoint movement() const;

   // In pixels per second. When the finger lifts, it is the one that it had just before. It is also
   // zero while the touch can still be a tap.
   SDL_FPoint speed() const;

private:
   void start(const SDL_FPoint &point);
   void move(const SDL_FPoint &point, float elapsedSeconds);
   bool hasBegunIn(const SDL_FRect &area) const;

   bool isTouched = false;
   bool wasTouched = false;
   bool isIgnored = false;
   bool hasMoved = false;
   bool hasSwiped = false;
   // Zero except on the frame in which the swipe is recognized.
   float swipedDistance = 0;
   SDL_FPoint firstPoint = {};
   SDL_FPoint lastPoint = {};
   SDL_FPoint lastMovement = {};
   SDL_FPoint currentSpeed = {};
};

} // namespace input
