#include "loading_spinner.h"

#include "gfx/shapes.h"
#include "ui/theme.h"

namespace ui {

namespace {

constexpr float kDegreesPerMillisecond = 0.36f;
constexpr uint64_t kMillisecondsPerTurn = 1000;
constexpr uint64_t kSpinnerDelayMilliseconds = 200;

constexpr float kCenter = LoadingSpinner::kSize / 2;
constexpr float kBorderWidth = 5;
constexpr float kBandHeight = 7;
constexpr float kButtonOuterRadius = 17;
constexpr float kButtonInnerRadius = 12;
constexpr float kButtonDotRadius = 6;

gfx::RoundedRect circle(float radius, SDL_Color color)
{
   return gfx::makeCircle(kCenter, kCenter, radius, color);
}

} // namespace

LoadingSpinner::LoadingSpinner(gfx::Renderer &targetRenderer)
   : renderer(targetRenderer)
{
   const gfx::SurfacePointer canvas = gfx::createCanvas(kSize, kSize);
   const SDL_Rect topHalf = {0, 0, kSize, kSize / 2};
   const SDL_Rect bottomHalf = {0, kSize / 2, kSize, kSize / 2};
   const float innerRadius = kCenter - kBorderWidth;

   gfx::paintRoundedRect(canvas.get(), circle(kCenter, gfx::kBlack));
   gfx::paintRoundedRect(canvas.get(), circle(innerRadius, kPokeballRedColor), topHalf);
   gfx::paintRoundedRect(canvas.get(), circle(innerRadius, gfx::kWhite), bottomHalf);
   gfx::paintRoundedRect(canvas.get(), {{kBorderWidth, kCenter - kBandHeight / 2, innerRadius * 2,
                                         kBandHeight}, 0, gfx::kBlack});
   gfx::paintRoundedRect(canvas.get(), circle(kButtonOuterRadius, gfx::kBlack));
   gfx::paintRoundedRect(canvas.get(), circle(kButtonInnerRadius, gfx::kWhite));
   gfx::paintRoundedRect(canvas.get(), circle(kButtonDotRadius, gfx::kBlack));
   pokeball = renderer.createTexture(canvas.get());
}

void LoadingSpinner::draw(float left, float top)
{
   const float degrees = (SDL_GetTicks64() % kMillisecondsPerTurn) * kDegreesPerMillisecond;
   renderer.drawRotatedTexture(pokeball.get(), {left, top, kSize, kSize}, degrees);
}

void LoadingSpinner::drawWaiting(const SDL_FRect &area)
{
   const uint64_t currentMilliseconds = SDL_GetTicks64();
   if (!isWaiting) waitStartMilliseconds = currentMilliseconds;
   isWaiting = true;
   if (currentMilliseconds - waitStartMilliseconds < kSpinnerDelayMilliseconds) return;
   draw(area.x + (area.w - kSize) / 2, area.y + (area.h - kSize) / 2);
}

void LoadingSpinner::finishWaiting()
{
   isWaiting = false;
}

} // namespace ui
