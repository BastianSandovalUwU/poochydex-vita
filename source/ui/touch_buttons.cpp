#include "touch_buttons.h"

#include <cmath>

namespace ui {

namespace {

constexpr int kButtonHeight = 40;
constexpr float kButtonPadding = 14;
constexpr float kGap = 14;
// The buttons are small for a finger. Their touch areas must not overlap.
constexpr float kTouchMargin = 6;
static_assert(kTouchMargin * 2 <= kGap);

constexpr gfx::FontSize kFontSize = gfx::FontSize::Small;

} // namespace

TouchButtons::TouchButtons(gfx::Renderer &targetRenderer)
   : renderer(targetRenderer),
     roundEnd(targetRenderer.createRoundedRect(kButtonHeight, kButtonHeight, kButtonHeight / 2.0f))
{
}

void TouchButtons::update(input::Gamepad &gamepad)
{
   const input::TouchScreen &touchScreen = gamepad.touchScreen();
   touchedAction.reset();
   for (const Button &button : buttons) {
      if (touchScreen.isPressed(button.touchArea)) touchedAction = button.action;
      if (touchScreen.isTapped(button.touchArea)) gamepad.press(button.action);
   }
}

void TouchButtons::clear()
{
   buttons.clear();
}

float TouchButtons::draw(const std::vector<Control> &controls, localization::Language language,
                         const SDL_FRect &area, gfx::TextAlignment alignment, SDL_Color textColor)
{
   float totalWidth = -kGap;
   for (const Control &control : controls) {
      const float width = widthOf(control, language);
      // Its text is not ready yet, and the position of all of them depends on it.
      if (width == 0) return 0;
      totalWidth += width + kGap;
   }

   SDL_FRect controlArea = {area.x, area.y + (area.h - kButtonHeight) / 2, 0, kButtonHeight};
   if (alignment == gfx::TextAlignment::Center) {
      controlArea.x += std::round((area.w - totalWidth) / 2);
   }
   if (alignment == gfx::TextAlignment::Right) controlArea.x += area.w - totalWidth;
   for (const Control &control : controls) {
      controlArea.w = widthOf(control, language);
      drawControl(control, language, controlArea, textColor);
      controlArea.x += controlArea.w + kGap;
   }
   return totalWidth;
}

const char *TouchButtons::labelOf(const Control &control, localization::Language language) const
{
   return control.label.in(language);
}

float TouchButtons::widthOf(const Control &control, localization::Language language)
{
   const float textWidth = renderer.measureText(labelOf(control, language), kFontSize);
   return control.action && textWidth > 0 ? textWidth + kButtonPadding * 2 : textWidth;
}

void TouchButtons::drawControl(const Control &control, localization::Language language,
                               const SDL_FRect &area, SDL_Color textColor)
{
   SDL_FRect textArea = area;
   SDL_Color color = kSecondaryTextColor;
   if (control.action) {
      const bool isTouched = touchedAction == control.action;
      drawBackground(area, isTouched ? kHighlightColor : kTrackColor);
      color = isTouched ? gfx::kBlack : textColor;
      textArea.x += kButtonPadding;
      buttons.push_back({input::withMargin(area, kTouchMargin), *control.action});
   }
   // The width it was measured with, so that the text is prepared only once.
   textArea.w = gfx::kScreenWidth;
   renderer.drawText(labelOf(control, language), textArea, kFontSize, color);
}

void TouchButtons::drawBackground(const SDL_FRect &area, SDL_Color color)
{
   const SDL_FRect leftEnd = {area.x, area.y, kButtonHeight, kButtonHeight};
   const SDL_FRect rightEnd = {area.x + area.w - kButtonHeight, area.y, kButtonHeight,
                               kButtonHeight};
   renderer.drawTexture(roundEnd.get(), leftEnd, color);
   renderer.drawTexture(roundEnd.get(), rightEnd, color);
   renderer.fillRect({area.x + kButtonHeight / 2, area.y, area.w - kButtonHeight, area.h}, color);
}

} // namespace ui
