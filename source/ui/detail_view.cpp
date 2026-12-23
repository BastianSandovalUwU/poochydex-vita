#include "detail_view.h"

#include "localization/names.h"
#include "localization/texts.h"
#include "ui/failure_message.h"
#include "ui/theme.h"

namespace ui {

namespace {

constexpr float kGap = DetailView::kGap;
constexpr float kContentTop = DetailView::kCardArea.y;

constexpr float kPanelLeft = DetailView::kPanelsArea.x;
constexpr int kPanelWidth = DetailView::kPanelWidth;
constexpr float kPanelRadius = 10;
constexpr int kStatsHeight = 290;
constexpr int kAbilitiesHeight = 92;
constexpr int kEntryHeight = 166;
constexpr SDL_FRect kStatsArea = {kPanelLeft, kContentTop, kPanelWidth, kStatsHeight};
constexpr SDL_FRect kAbilitiesArea = {kPanelLeft, kStatsArea.y + kStatsHeight + kGap, kPanelWidth,
                                      kAbilitiesHeight};
constexpr SDL_FRect kEntryArea = {kPanelLeft, kAbilitiesArea.y + kAbilitiesHeight + kGap,
                                  kPanelWidth, kEntryHeight};
static_assert(kEntryArea.y + kEntryHeight == kContentTop + DetailCard::kHeight);
static_assert(kContentTop + DetailCard::kHeight + kGap == kFooterTop);

constexpr float kPanelPadding = 20;
constexpr float kPanelLabelTop = 12;
constexpr float kPanelLabelHeight = 26;
constexpr float kAbilityWidth = 242;
constexpr float kAbilityNameTop = 40;
constexpr float kAbilityNameHeight = 36;
constexpr float kEntryTextTop = 46;
constexpr float kEntryTextHeight = kEntryHeight - kEntryTextTop - kPanelLabelTop;

constexpr float kGenusGap = 20;
// Puts the genus on the same baseline as the name, which has a bigger font.
constexpr float kGenusDrop = 5;

std::string abilityLabel(const api::PokemonAbility &ability, localization::Language language)
{
   if (ability.isHidden) return texts::kHiddenAbility.in(language);
   return texts::kAbility.in(language) + (" " + std::to_string(ability.slot));
}

} // namespace

DetailView::DetailView(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
                       TouchButtons &screenButtons, const Settings &userSettings,
                       const api::DetailLoader &pokemonDetailLoader)
   : renderer(targetRenderer),
     touchButtons(screenButtons),
     settings(userSettings),
     detailLoader(pokemonDetailLoader),
     detailCard(targetRenderer, imageLoader),
     statsTable(targetRenderer),
     loadingSpinner(targetRenderer),
     statsBackground(targetRenderer.createRoundedRect(kPanelWidth, kStatsHeight, kPanelRadius)),
     abilitiesBackground(
        targetRenderer.createRoundedRect(kPanelWidth, kAbilitiesHeight, kPanelRadius)),
     entryBackground(targetRenderer.createRoundedRect(kPanelWidth, kEntryHeight, kPanelRadius))
{
}

void DetailView::draw(const api::PokemonSummary &pokemon, const std::string &position,
                      PictureKind chosenPicture, const std::vector<Control> &controls)
{
   drawWithoutPanels(pokemon, position, chosenPicture, controls);
   drawPanels();
   const localization::Language language = settings.language();
   const api::PokemonDetail *detail = detailLoader.find(pokemon.pokeApiName);
   const std::optional<api::LoadFailure> failure = detailLoader.failure(pokemon.pokeApiName);
   if (!detail && !failure) {
      loadingSpinner.drawWaiting(kStatsArea);
      return;
   }
   loadingSpinner.finishWaiting();
   if (detail) {
      statsTable.draw(detail->stats, language, kStatsArea);
      drawAbilities(detail->abilities);
      drawEntry(*detail);
   } else {
      drawFailureMessage(renderer, touchButtons, *failure, language, kStatsArea);
   }
}

void DetailView::drawWithoutPanels(const api::PokemonSummary &pokemon,
                                   const std::string &position, PictureKind chosenPicture,
                                   const std::vector<Control> &controls)
{
   const localization::Language language = settings.language();
   const api::PokemonDetail *detail = detailLoader.find(pokemon.pokeApiName);
   drawHeader(pokemon, detail, position);
   drawFooterBar(renderer, touchButtons, controls, language);
   detailCard.draw(pokemon, detail, language, chosenPicture, kCardArea.x, kCardArea.y);
}

void DetailView::drawHeader(const api::PokemonSummary &pokemon, const api::PokemonDetail *detail,
                            const std::string &position)
{
   const localization::Language language = settings.language();
   // PokeAPI only has the name of the species.
   const localization::LocalizedText &name =
      detail && !pokemon.formGroup ? detail->name : pokemon.fullName;
   drawHeaderBar(renderer, position);
   const float nameWidth =
      renderer.drawText(name.in(language), kHeaderContentArea, gfx::FontSize::Large, kTextColor);
   if (!detail) return;

   SDL_FRect genusArea = kHeaderContentArea;
   genusArea.x += nameWidth + kGenusGap;
   genusArea.y += kGenusDrop;
   genusArea.w -= nameWidth + kGenusGap;
   renderer.drawText(detail->genus.in(language), genusArea, gfx::FontSize::Medium,
                     kSecondaryTextColor);
}

void DetailView::drawPanels()
{
   renderer.drawTexture(statsBackground.get(), kStatsArea, kPanelColor);
   renderer.drawTexture(abilitiesBackground.get(), kAbilitiesArea, kPanelColor);
   renderer.drawTexture(entryBackground.get(), kEntryArea, kPanelColor);
}

void DetailView::drawAbilities(const std::vector<api::PokemonAbility> &abilities)
{
   const localization::Language language = settings.language();
   const auto fontSizeFor = [this](const std::string &name) {
      const bool isTooWide = renderer.measureText(name, gfx::FontSize::Medium) > kAbilityWidth;
      return isTooWide ? gfx::FontSize::Small : gfx::FontSize::Medium;
   };
   float left = kAbilitiesArea.x + kPanelPadding;
   for (const api::PokemonAbility &ability : abilities) {
      renderer.drawText(abilityLabel(ability, language),
                        {left, kAbilitiesArea.y + kPanelLabelTop, kAbilityWidth, kPanelLabelHeight},
                        gfx::FontSize::Small, kSecondaryTextColor);
      const std::string &name = ability.name.in(language);
      renderer.drawText(name,
                        {left, kAbilitiesArea.y + kAbilityNameTop, kAbilityWidth,
                         kAbilityNameHeight},
                        fontSizeFor(name), kTextColor);
      left += kAbilityWidth;
   }
}

void DetailView::drawEntry(const api::PokemonDetail &detail)
{
   const float left = kEntryArea.x + kPanelPadding;
   const float width = kEntryArea.w - kPanelPadding * 2;
   const localization::Language language = settings.language();
   const std::string game = localization::gameName(detail.entryGame.in(language), language);
   renderer.drawText(texts::kPokedexEntry.in(language) + ("  -  " + game),
                     {left, kEntryArea.y + kPanelLabelTop, width, kPanelLabelHeight},
                     gfx::FontSize::Small, kSecondaryTextColor);
   renderer.drawParagraph(detail.entryText.in(language),
                          {left, kEntryArea.y + kEntryTextTop, width, kEntryTextHeight},
                          gfx::FontSize::Medium, kTextColor);
}

} // namespace ui
