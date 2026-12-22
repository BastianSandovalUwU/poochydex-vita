#include "failure_message.h"

#include "localization/texts.h"
#include "ui/theme.h"

namespace ui {

namespace {

constexpr float kLineHeight = 40;

const localization::Text &explanationOf(api::FailureReason reason)
{
   switch (reason) {
   case api::FailureReason::NoConnection:
      return texts::kNoConnection;
   case api::FailureReason::UnexpectedResponse:
      return texts::kUnexpectedResponse;
   default:
      return texts::kRequestFailed;
   }
}

} // namespace

void drawFailureMessage(gfx::Renderer &renderer, TouchButtons &touchButtons,
                        const api::LoadFailure &failure, localization::Language language,
                        const SDL_FRect &area)
{
   const int lineCount = failure.technicalDetail.empty() ? 2 : 3;
   SDL_FRect line = {area.x, area.y + (area.h - kLineHeight * lineCount) / 2, area.w, kLineHeight};
   renderer.drawText(explanationOf(failure.reason).in(language), line, gfx::FontSize::Medium,
                     kWarningColor, gfx::TextAlignment::Center);
   if (!failure.technicalDetail.empty()) {
      line.y += kLineHeight;
      renderer.drawText(failure.technicalDetail, line, gfx::FontSize::Small, kSecondaryTextColor,
                        gfx::TextAlignment::Center);
   }
   line.y += kLineHeight;
   touchButtons.draw({{texts::kRetry, input::Action::Retry}}, language, line,
                     gfx::TextAlignment::Center);
}

} // namespace ui
