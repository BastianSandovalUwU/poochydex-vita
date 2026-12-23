#include "pokemon_card.h"

#include "gfx/shapes.h"
#include "localization/texts.h"
#include "ui/form_colors.h"
#include "ui/pokeball_card.h"
#include "ui/pokemon_labels.h"
#include "ui/theme.h"

namespace ui {

namespace {

// Space around the card, inside its texture, for the shadow and the highlight.
constexpr int kMargin = 8;
constexpr int kTextureWidth = PokemonCard::kWidth + kMargin * 2;
constexpr int kTextureHeight = PokemonCard::kHeight + kMargin * 2;
constexpr float kHighlightWidth = 5;

constexpr float kCornerRadius = 10;
constexpr int kBandHeight = 8;
constexpr float kButtonOuterRadius = 14;
constexpr float kButtonInnerRadius = 10;
constexpr PokeballCard kCard = {{kMargin, kMargin, PokemonCard::kWidth, PokemonCard::kHeight},
                                kCornerRadius, kBandHeight, kButtonOuterRadius,
                                kButtonInnerRadius};

constexpr int kBadgeWidth = 87;
constexpr int kBadgeHeight = 24;
constexpr float kBadgeRadius = 6;
constexpr float kBadgeGap = 4;
constexpr TypeBadgeStyle kBadgeStyle = {kBadgeWidth, kBadgeHeight, kBadgeRadius, kBadgeGap,
                                        gfx::FontSize::Tiny};

constexpr int kFormLabelWidth = 116;
constexpr int kFormLabelHeight = 22;
constexpr float kFormLabelTop = 35;
// Some of the colors of the labels are close to the red of the card.
constexpr int kFormLabelBorder = 2;

constexpr float kTextPadding = 6;
constexpr float kNumberTop = 4;
constexpr float kNumberHeight = 28;
constexpr float kIconCenterTop = 82;
constexpr float kIconSize = 100;
constexpr float kSelectedIconSize = 114;
constexpr float kNameTop = 129;
constexpr float kNameHeight = 32;
constexpr float kTypesTop = 163;

void paintHighlight(SDL_Surface *canvas)
{
   const SDL_FRect area = {kCard.area.x - kHighlightWidth, kCard.area.y - kHighlightWidth,
                           kCard.area.w + kHighlightWidth * 2, kCard.area.h + kHighlightWidth * 2};
   gfx::paintRoundedRect(canvas, {area, kCornerRadius + kHighlightWidth, kHighlightColor});
}

gfx::SurfacePointer paintBackground(bool isSelected)
{
   gfx::SurfacePointer canvas = gfx::createCanvas(kTextureWidth, kTextureHeight);
   if (isSelected) {
      paintHighlight(canvas.get());
   } else {
      paintCardShadow(canvas.get(), kCard);
   }
   paintPokeballCard(canvas.get(), kCard);
   return canvas;
}

} // namespace

PokemonCard::PokemonCard(gfx::Renderer &targetRenderer, gfx::TextureLoader &iconLoader)
   : renderer(targetRenderer),
     textureLoader(iconLoader),
     typeBadges(targetRenderer, kBadgeStyle),
     background(targetRenderer.createTexture(paintBackground(false).get())),
     selectedBackground(targetRenderer.createTexture(paintBackground(true).get())),
     formLabelBackground(targetRenderer.createRoundedRect(kFormLabelWidth, kFormLabelHeight,
                                                          kFormLabelHeight / 2.0f)),
     formLabelOutline(targetRenderer.createRoundedRect(
        kFormLabelWidth + kFormLabelBorder * 2, kFormLabelHeight + kFormLabelBorder * 2,
        kFormLabelHeight / 2.0f + kFormLabelBorder))
{
}

void PokemonCard::draw(const api::PokemonSummary &pokemon, localization::Language language,
                       float left, float top, bool isSelected)
{
   const SDL_FRect textureArea = {left - kMargin, top - kMargin, kTextureWidth, kTextureHeight};
   renderer.drawTexture(isSelected ? selectedBackground.get() : background.get(), textureArea);
   drawIcon(pokemon.iconUrl, left, top, isSelected);
   if (pokemon.formGroup) drawFormLabel(*pokemon.formGroup, language, left, top);

   const float textLeft = left + kTextPadding;
   const float textWidth = kWidth - kTextPadding * 2;
   renderer.drawText("N\u00b0 " + formatNumber(pokemon.number),
                     {textLeft, top + kNumberTop, textWidth, kNumberHeight},
                     gfx::FontSize::Small, gfx::kWhite, gfx::TextAlignment::Center);
   renderer.drawText(pokemon.name.in(language),
                     {textLeft, top + kNameTop, textWidth, kNameHeight}, gfx::FontSize::Medium,
                     gfx::kBlack, gfx::TextAlignment::Center);
   typeBadges.draw(pokemon, language, left + kWidth / 2.0f, top + kTypesTop);
}

void PokemonCard::drawIcon(const std::string &iconUrl, float left, float top, bool isSelected)
{
   const float size = isSelected ? kSelectedIconSize : kIconSize;
   const SDL_FRect area = {left + (kWidth - size) / 2, top + kIconCenterTop - size / 2, size, size};
   renderer.drawTexture(textureLoader.find(iconUrl), area);
}

void PokemonCard::drawFormLabel(api::FormGroup group, localization::Language language, float left,
                                float top)
{
   const int groupIndex = static_cast<int>(group);
   const LabelColors &colors = kFormColors[groupIndex];
   const SDL_FRect area = {left + (kWidth - kFormLabelWidth) / 2.0f, top + kFormLabelTop,
                           kFormLabelWidth, kFormLabelHeight};
   const SDL_FRect outlineArea = {area.x - kFormLabelBorder, area.y - kFormLabelBorder,
                                  area.w + kFormLabelBorder * 2, area.h + kFormLabelBorder * 2};
   renderer.drawTexture(formLabelOutline.get(), outlineArea);
   renderer.drawTexture(formLabelBackground.get(), area, colors.background);
   renderer.drawText(texts::kFormLabels[groupIndex].in(language), area, gfx::FontSize::Tiny,
                     colors.text, gfx::TextAlignment::Center);
}

} // namespace ui
