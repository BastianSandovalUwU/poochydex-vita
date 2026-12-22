#include "type_badges.h"

#include "localization/names.h"

namespace ui {

namespace {

struct TypeColor {
   const char *type;
   SDL_Color color;
};

// Sampled from the type icons of the web app.
constexpr TypeColor kTypeColors[] = {
   {"Normal", {0x9f, 0xa1, 0x9f, 0xff}},   {"Fighting", {0xff, 0x80, 0x00, 0xff}},
   {"Flying", {0x81, 0xb9, 0xef, 0xff}},   {"Poison", {0x90, 0x40, 0xcc, 0xff}},
   {"Ground", {0x91, 0x51, 0x21, 0xff}},   {"Rock", {0xaf, 0xa9, 0x81, 0xff}},
   {"Bug", {0x91, 0xa1, 0x19, 0xff}},      {"Ghost", {0x70, 0x41, 0x70, 0xff}},
   {"Steel", {0x60, 0xa1, 0xb8, 0xff}},    {"Fire", {0xe6, 0x28, 0x29, 0xff}},
   {"Water", {0x29, 0x80, 0xef, 0xff}},    {"Grass", {0x3f, 0xa1, 0x29, 0xff}},
   {"Electric", {0xfa, 0xc0, 0x00, 0xff}}, {"Psychic", {0xef, 0x41, 0x79, 0xff}},
   {"Ice", {0x3f, 0xd8, 0xff, 0xff}},      {"Dragon", {0x50, 0x61, 0xe1, 0xff}},
   {"Dark", {0x50, 0x41, 0x3f, 0xff}},     {"Fairy", {0xef, 0x71, 0xef, 0xff}},
};
constexpr SDL_Color kUnknownTypeColor = {0xa0, 0xae, 0xc0, 0xff};

SDL_Color colorOf(const std::string &type)
{
   for (const TypeColor &entry : kTypeColors) {
      if (type == entry.type) return entry.color;
   }
   return kUnknownTypeColor;
}

} // namespace

TypeBadges::TypeBadges(gfx::Renderer &targetRenderer, const TypeBadgeStyle &badgeStyle)
   : renderer(targetRenderer),
     style(badgeStyle),
     background(targetRenderer.createRoundedRect(style.width, style.height, style.cornerRadius))
{
}

void TypeBadges::draw(const api::PokemonSummary &pokemon, localization::Language language,
                      float centerLeft, float top)
{
   if (pokemon.type.empty()) return;
   if (pokemon.type2.empty()) {
      drawBadge(pokemon.type, language, centerLeft - style.width / 2.0f, top);
      return;
   }
   drawBadge(pokemon.type, language, centerLeft - style.gap / 2 - style.width, top);
   drawBadge(pokemon.type2, language, centerLeft + style.gap / 2, top);
}

void TypeBadges::drawBadge(const std::string &type, localization::Language language, float left,
                           float top)
{
   const SDL_FRect area = {left, top, (float)style.width, (float)style.height};
   renderer.drawTexture(background.get(), area, colorOf(type));
   renderer.drawText(localization::typeName(type, language), area, style.fontSize, gfx::kWhite,
                     gfx::TextAlignment::Center);
}

} // namespace ui
