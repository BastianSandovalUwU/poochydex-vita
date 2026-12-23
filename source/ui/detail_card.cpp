#include "detail_card.h"

#include <algorithm>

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

constexpr int kBadgeWidth = 130;
constexpr int kBadgeHeight = 32;
constexpr float kBadgeRadius = 8;
constexpr float kBadgeGap = 8;
constexpr TypeBadgeStyle kBadgeStyle = {kBadgeWidth, kBadgeHeight, kBadgeRadius, kBadgeGap,
                                        gfx::FontSize::Medium};

constexpr float kTitleTop = 14;
constexpr float kTitleHeight = 34;
constexpr float kTitlePadding = 10;
constexpr float kTitleWidth = DetailCard::kWidth - kTitlePadding * 2;
constexpr float kPictureCenterTop = 254;
constexpr int kPictureSize = 384;
constexpr float kArtFrameRadius = 14;
constexpr float kArtFramePadding = 12;
// The icon has 128 pixels: any bigger it would look blurry.
constexpr float kIconSize = 256;
constexpr float kTypesTop = 460;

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

// Returns nullptr for the usual picture, which does not need any text.
const texts::PictureTexts *findPictureTexts(PictureKind kind)
{
   switch (kind) {
   case PictureKind::HomeShiny: return &texts::kShiny;
   case PictureKind::SugimoriArt: return &texts::kSugimori;
   case PictureKind::GlobalLinkArt: return &texts::kGlobalLink;
   default: return nullptr;
   }
}

} // namespace

DetailCard::DetailCard(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader)
   : renderer(targetRenderer),
     textureLoader(imageLoader),
     typeBadges(targetRenderer, kBadgeStyle),
     background(targetRenderer.createTexture(paintBackground().get())),
     artFrame(targetRenderer.createRoundedRect(kPictureSize, kPictureSize, kArtFrameRadius))
{
}

void DetailCard::draw(const api::PokemonSummary &pokemon, const api::PokemonDetail *detail,
                      localization::Language language, PictureKind chosenPicture, float left,
                      float top)
{
   const PictureKind kind = availablePicture(pokemon, chosenPicture);
   renderer.drawTexture(background.get(), {left, top, kWidth, kHeight});
   drawTitle(titleOf(pokemon, kind, language), left, top);
   drawPicture(pokemon, kind, left, top);
   typeBadges.draw(pokemon, language, left + kWidth / 2.0f, top + kTypesTop);
   drawMeasure(texts::kHeight.in(language), detail ? formatHeight(detail->heightDecimeters) : "",
               left, top);
   drawMeasure(texts::kWeight.in(language), detail ? formatWeight(detail->weightHectograms) : "",
               left + kMeasureWidth, top);
}

std::string DetailCard::titleOf(const api::PokemonSummary &pokemon, PictureKind kind,
                                localization::Language language)
{
   const std::string number = "N\u00b0 " + formatNumber(pokemon.number);
   const texts::PictureTexts *pictureTexts = findPictureTexts(kind);
   if (!pictureTexts) return number;

   const std::string &url = pictureUrl(pokemon, kind);
   const localization::Text &text = textureLoader.findLoaded(url)  ? pictureTexts->name
                                    : textureLoader.hasFailed(url) ? pictureTexts->notAvailable
                                                                   : pictureTexts->loading;
   return number + "  -  " + text.in(language);
}

void DetailCard::drawTitle(const std::string &title, float left, float top)
{
   const bool isTooWide = renderer.measureText(title, gfx::FontSize::Medium) > kTitleWidth;
   renderer.drawText(title, {left + kTitlePadding, top + kTitleTop, kTitleWidth, kTitleHeight},
                     isTooWide ? gfx::FontSize::Small : gfx::FontSize::Medium, gfx::kWhite,
                     gfx::TextAlignment::Center);
}

void DetailCard::drawPicture(const api::PokemonSummary &pokemon, PictureKind kind, float left,
                             float top)
{
   SDL_Texture *picture = textureLoader.find(pictureUrl(pokemon, kind));
   if (!picture) {
      drawPlaceholder(pokemon, kind, left, top);
      return;
   }
   float size = kPictureSize;
   // The ones of Sugimori have a white background, which would look cut out over the card.
   if (kind == PictureKind::SugimoriArt) {
      drawInPictureArea(artFrame.get(), size, left, top);
      size -= kArtFramePadding * 2;
   }
   drawInPictureArea(picture, size, left, top);
}

// The Home model stays while another picture loads, but it is only downloaded to replace one that
// has failed.
void DetailCard::drawPlaceholder(const api::PokemonSummary &pokemon, PictureKind kind, float left,
                                 float top)
{
   const bool isNeeded = textureLoader.hasFailed(pictureUrl(pokemon, kind));
   SDL_Texture *model = isNeeded ? textureLoader.find(pokemon.homeUrl)
                                 : textureLoader.findLoaded(pokemon.homeUrl);
   if (model) {
      drawInPictureArea(model, kPictureSize, left, top);
   } else {
      drawInPictureArea(textureLoader.find(pokemon.iconUrl), kIconSize, left, top);
   }
}

void DetailCard::drawInPictureArea(SDL_Texture *picture, float size, float left, float top)
{
   if (!picture) return;
   int pictureWidth = 0;
   int pictureHeight = 0;
   SDL_QueryTexture(picture, nullptr, nullptr, &pictureWidth, &pictureHeight);
   const float scale = size / std::max(pictureWidth, pictureHeight);
   const float width = pictureWidth * scale;
   const float height = pictureHeight * scale;
   renderer.drawTexture(picture, {left + (kWidth - width) / 2,
                                  top + kPictureCenterTop - height / 2, width, height});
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
