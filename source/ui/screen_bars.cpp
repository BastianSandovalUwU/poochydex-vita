#include "screen_bars.h"

#include "ui/theme.h"

namespace ui {

std::string positionOf(const PokemonSelection &selection)
{
   const int position = selection.isEmpty() ? 0 : selection.index() + 1;
   return std::to_string(position) + " / " + std::to_string(selection.count());
}

void drawHeaderBar(gfx::Renderer &renderer, const std::string &position)
{
   renderer.fillRect({0, 0, gfx::kScreenWidth, kHeaderHeight}, kPanelColor);
   renderer.drawText(position, kHeaderContentArea, gfx::FontSize::Medium, kTextColor,
                     gfx::TextAlignment::Right);
}

float drawFooterBar(gfx::Renderer &renderer, TouchButtons &touchButtons,
                    const std::vector<Control> &controls, localization::Language language)
{
   renderer.fillRect({0, kFooterTop, gfx::kScreenWidth, kFooterHeight}, kPanelColor);
   return touchButtons.draw(controls, language, kFooterContentArea, gfx::TextAlignment::Right);
}

} // namespace ui
