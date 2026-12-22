#include "detail_card.h"

#include "gfx/shapes.h"
#include "localization/texts.h"
#include "ui/pokeball_card.h"
#include "ui/pokemon_labels.h"
#include "ui/theme.h"

namespace ui {

namespace {

constexpr float kCornerRadius = 14;
constexpr int kBandHeight = 14;
constexpr float kButtonOuterRadius = 36;
constexpr float kButtonInnerRadius = 26;
constexpr PokeballCard kCard = {{0, 0, DetailCard::kWidth, DetailCard::kHeight},
                                kCornerRadius, kBandHeight, kButtonOuterRadius,
                                kButtonInnerRadius};

constexpr int kBadgeWidth = 120;
constexpr int kBadgeHeight = 32;
constexpr float kBadgeRadius = 8;
constexpr float kBadgeGap = 8;
constexpr TypeBadgeStyle kBadgeStyle = {kBadgeWidth, kBadgeHeight, kBadgeRadius, kBadgeGap,
                                        gfx::FontSize::Medium};

constexpr float kTitleTop = 14;
constexpr float kTitleHeight = 34;
constexpr float kModelCenterTop = 254;
constexpr float kModelSize = 384;
// The icon has 128 pixels: any bigger it would look blurry.
constexpr float kIconSize = 256;
constexpr float kTypesTop = 470;

constexpr float kMeasureWidth = DetailCard::kWidth / 2.0f;
constexpr float kMeasureLabelTop = 512;
constexpr float kMeasureLabelHeight = 22;
constexpr float kMeasureValueTop = 534;
constexpr float kMeasureValueHeight = 32;

gfx::SurfacePointer paintBackground()
{
   gfx::SurfacePointer canvas = gfx::createCanvas(DetailCard::kWidth, DetailCard::kHeight);
   paintPokeballCard(canvas.get(), kCard);
   return canvas;
}

} // namespace

DetailCard::DetailCard(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader)
   : renderer(targetRenderer),
     textureLoader(imageLoader),
     typeBadges(targetRenderer, kBadgeStyle),
     background(targetRenderer.createTexture(paintBackground().get()))
{
}

void DetailCard::draw(const api::PokemonSummary &pokemon, const api::PokemonDetail *detail,
                      localization::Language language, bool isShiny, float left, float top)
{
   std::string title = "N\u00b0 " + formatNumber(pokemon.number);
   SDL_Texture *model = textureLoader.find(pokemon.homeUrl);
   if (isShiny) {
      title += "  -  ";
      // The normal model stays while the shiny one loads.
      SDL_Texture *shinyModel = textureLoader.find(pokemon.homeShinyUrl);
      if (shinyModel) {
         model = shinyModel;
         title += texts::kShiny.in(language);
      } else if (textureLoader.hasFailed(pokemon.homeShinyUrl)) {
         title += texts::kShinyNotAvailable.in(language);
      } else {
         title += texts::kLoadingShiny.in(language);
      }
   }

   renderer.drawTexture(background.get(), {left, top, kWidth, kHeight});
   drawTitle(title, left, top);
   drawModel(pokemon, model, left, top);
   typeBadges.draw(pokemon, language, left + kWidth / 2.0f, top + kTypesTop);
   drawMeasure(texts::kHeight.in(language), detail ? formatHeight(detail->heightDecimeters) : "",
               left, top);
   drawMeasure(texts::kWeight.in(language), detail ? formatWeight(detail->weightHectograms) : "",
               left + kMeasureWidth, top);
}

void DetailCard::drawTitle(const std::string &title, float left, float top)
{
   renderer.drawText(title, {left, top + kTitleTop, kWidth, kTitleHeight}, gfx::FontSize::Medium,
                     gfx::kWhite, gfx::TextAlignment::Center);
}

void DetailCard::drawModel(const api::PokemonSummary &pokemon, SDL_Texture *model, float left,
                           float top)
{
   const float size = model ? kModelSize : kIconSize;
   SDL_Texture *picture = model ? model : textureLoader.find(pokemon.iconUrl);
   renderer.drawTexture(picture, {left + (kWidth - size) / 2, top + kModelCenterTop - size / 2,
                                  size, size});
}

void DetailCard::drawMeasure(const char *label, const std::string &value, float left, float top)
{
   renderer.drawText(label, {left, top + kMeasureLabelTop, kMeasureWidth, kMeasureLabelHeight},
                     gfx::FontSize::Small, kSecondaryTextOnWhiteColor,
                     gfx::TextAlignment::Center);
   renderer.drawText(value, {left, top + kMeasureValueTop, kMeasureWidth, kMeasureValueHeight},
                     gfx::FontSize::Medium, gfx::kBlack, gfx::TextAlignment::Center);
}

} // namespace ui
