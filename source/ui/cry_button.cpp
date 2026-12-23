#include "cry_button.h"

#include <algorithm>
#include <cmath>

#include "gfx/shapes.h"
#include "localization/texts.h"
#include "ui/detail_view.h"
#include "ui/theme.h"

namespace ui {

namespace {

constexpr SDL_FRect kCardArea = DetailView::kCardArea;
constexpr float kCenterLeft = kCardArea.x + kCardArea.w / 2;
constexpr int kCircleSize = 44;
constexpr SDL_FRect kCircleArea = {kCenterLeft - kCircleSize / 2, kCardArea.y + 498, kCircleSize,
                                   kCircleSize};
constexpr int kIconSize = 28;
constexpr SDL_FRect kIconArea = {kCenterLeft - kIconSize / 2,
                                 kCircleArea.y + (kCircleSize - kIconSize) / 2, kIconSize,
                                 kIconSize};
constexpr float kLabelWidth = 110;
constexpr SDL_FRect kLabelArea = {kCenterLeft - kLabelWidth / 2, kCircleArea.y + kCircleSize + 2,
                                  kLabelWidth, 24};
// The whole space between the height and the weight, because the circle is small for a finger.
constexpr SDL_FRect kTouchArea = {kLabelArea.x, kCardArea.y + 494, kLabelWidth, 86};

// A speaker with two sound waves. The positions go from -1 to 1.
bool isInSpeaker(float left, float top)
{
   constexpr float kBackLeft = -0.9f;
   constexpr float kConeLeft = -0.5f;
   constexpr float kFrontLeft = 0.0f;
   constexpr float kBackHalfHeight = 0.28f;
   constexpr float kWaveCenter = 0.0f;
   constexpr float kWaveRadii[] = {0.45f, 0.85f};
   constexpr float kWaveHalfWidth = 0.09f;

   const float height = std::fabs(top);
   if (left >= kBackLeft && left <= kFrontLeft) {
      return height <= kBackHalfHeight + std::max(left - kConeLeft, 0.0f);
   }
   const float distance = std::hypot(left - kWaveCenter, top);
   for (float waveRadius : kWaveRadii) {
      const bool isInRing = std::fabs(distance - waveRadius) <= kWaveHalfWidth;
      if (isInRing && left - kWaveCenter >= height) return true;
   }
   return false;
}

const char *failureLabel(const api::LoadFailure &failure, localization::Language language)
{
   const bool isOffline = failure.reason == api::FailureReason::NoConnection;
   return (isOffline ? texts::kCryOffline : texts::kCryFailed).in(language);
}

} // namespace

CryButton::CryButton(gfx::Renderer &targetRenderer, const TouchButtons &screenButtons,
                     const Settings &userSettings)
   : renderer(targetRenderer),
     touchButtons(screenButtons),
     settings(userSettings),
     circle(targetRenderer.createRoundedRect(kCircleSize, kCircleSize, kCircleSize / 2.0f)),
     speakerIcon(targetRenderer.createTexture(gfx::paintFigure(kIconSize, isInSpeaker).get()))
{
}

void CryButton::update(input::Gamepad &gamepad)
{
   isTouched = gamepad.touchScreen().isPressed(kTouchArea);
   if (isTapped(gamepad)) gamepad.press(input::Action::PlayCry);
}

bool CryButton::isTapped(const input::Gamepad &gamepad) const
{
   return gamepad.touchScreen().isTapped(kTouchArea);
}

void CryButton::draw(const CryPlayer &player, const Control &control)
{
   const localization::Language language = settings.language();
   drawIcon(player.state());
   switch (player.state()) {
   case CryPlayer::State::Silent:
      drawLabel(touchButtons.labelOf(control, language), kSecondaryTextOnWhiteColor);
      break;
   case CryPlayer::State::Loading:
   case CryPlayer::State::Playing: {
      const bool isOld = player.kind() == api::CryKind::Old;
      drawLabel((isOld ? texts::kOldCry : texts::kCurrentCry).in(language), gfx::kBlack);
      break;
   }
   case CryPlayer::State::Failed:
      drawLabel(failureLabel(*player.failure(), language), kPokeballRedColor);
      break;
   }
}

void CryButton::drawIcon(CryPlayer::State state)
{
   SDL_Color circleColor = kPanelColor;
   SDL_Color iconColor = kTextColor;
   if (isTouched || state == CryPlayer::State::Playing) {
      circleColor = kHighlightColor;
      iconColor = gfx::kBlack;
   } else if (state == CryPlayer::State::Loading) {
      iconColor = kSecondaryTextColor;
   }
   renderer.drawTexture(circle.get(), kCircleArea, circleColor);
   renderer.drawTexture(speakerIcon.get(), kIconArea, iconColor);
}

void CryButton::drawLabel(const char *label, SDL_Color color)
{
   renderer.drawText(label, kLabelArea, gfx::FontSize::Small, color, gfx::TextAlignment::Center);
}

} // namespace ui
