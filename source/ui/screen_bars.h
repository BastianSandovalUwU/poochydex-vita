#pragma once

#include <string>
#include <vector>

#include "gfx/renderer.h"
#include "localization/language.h"
#include "ui/pokemon_selection.h"
#include "ui/touch_buttons.h"

// The bars at the top and at the bottom that all the screens have.
namespace ui {

constexpr int kHeaderHeight = 56;
constexpr int kFooterHeight = 52;
constexpr int kFooterTop = gfx::kScreenHeight - kFooterHeight;

constexpr float kContentLeft = 52;
constexpr float kContentWidth = gfx::kScreenWidth - kContentLeft * 2;
constexpr SDL_FRect kHeaderContentArea = {kContentLeft, 0, kContentWidth, kHeaderHeight};
constexpr SDL_FRect kFooterContentArea = {kContentLeft, kFooterTop, kContentWidth, kFooterHeight};

// "25 / 1025"
std::string positionOf(const PokemonSelection &selection);

// With the position of the Pokemon on the right.
void drawHeaderBar(gfx::Renderer &renderer, const std::string &position);

// With the available controls on the right. Returns their width.
float drawFooterBar(gfx::Renderer &renderer, TouchButtons &touchButtons,
                    const std::vector<Control> &controls, localization::Language language);

} // namespace ui
