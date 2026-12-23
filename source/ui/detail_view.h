#pragma once

#include <string>
#include <vector>

#include "api/detail_loader.h"
#include "gfx/renderer.h"
#include "gfx/texture_loader.h"
#include "ui/detail_card.h"
#include "ui/loading_spinner.h"
#include "ui/pokemon_pictures.h"
#include "ui/screen_bars.h"
#include "ui/settings.h"
#include "ui/stats_table.h"
#include "ui/touch_buttons.h"

namespace ui {

// They stay when the Pokemon changes, also for the ones that do not have them.
struct DetailChoices {
   PictureKind picture = PictureKind::Home;
   // Name used by PokeAPI for the game of the Pokedex entry. Empty for the most recent one.
   std::string game;
};

// Draws everything about a Pokemon, on the GamePad or on the TV.
class DetailView {
public:
   static constexpr int kGap = 16;
   static constexpr SDL_FRect kCardArea = {kContentLeft, kHeaderHeight + kGap, DetailCard::kWidth,
                                           DetailCard::kHeight};
   static constexpr int kPanelWidth = (int)kContentWidth - DetailCard::kWidth - kGap;
   static constexpr SDL_FRect kPanelsArea = {kCardArea.x + DetailCard::kWidth + kGap, kCardArea.y,
                                             kPanelWidth, DetailCard::kHeight};
   static constexpr int kEntryHeight = 166;
   static constexpr SDL_FRect kEntryArea = {kPanelsArea.x,
                                            kPanelsArea.y + kPanelsArea.h - kEntryHeight,
                                            kPanelWidth, kEntryHeight};
   static constexpr float kPanelPadding = 20;
   static constexpr float kPanelLabelTop = 12;
   static constexpr float kPanelLabelHeight = 26;
   static constexpr float kEntryTextTop = 46;
   static constexpr SDL_FRect kEntryLabelArea = {kEntryArea.x + kPanelPadding,
                                                 kEntryArea.y + kPanelLabelTop,
                                                 kPanelWidth - kPanelPadding * 2,
                                                 kPanelLabelHeight};
   static constexpr SDL_FRect kEntryTextArea = {kEntryLabelArea.x, kEntryArea.y + kEntryTextTop,
                                                kEntryLabelArea.w,
                                                kEntryHeight - kEntryTextTop - kPanelLabelTop};

   DetailView(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
              TouchButtons &screenButtons, const Settings &userSettings,
              const api::DetailLoader &pokemonDetailLoader);

   // The detail must have been requested to its loader.
   void draw(const api::PokemonSummary &pokemon, const std::string &position,
             const DetailChoices &choices, const std::vector<Control> &controls);

   // Everything except the panels, whose area is left empty.
   void drawWithoutPanels(const api::PokemonSummary &pokemon, const std::string &position,
                          PictureKind chosenPicture, const std::vector<Control> &controls);

private:
   void drawHeader(const api::PokemonSummary &pokemon, const api::PokemonDetail *detail,
                   const std::string &position);
   void drawPanels();
   void drawAbilities(const std::vector<api::PokemonAbility> &abilities);
   void drawEntry(const api::PokemonDetail &detail, const std::string &chosenGame);

   gfx::Renderer &renderer;
   TouchButtons &touchButtons;
   const Settings &settings;
   const api::DetailLoader &detailLoader;
   DetailCard detailCard;
   StatsTable statsTable;
   LoadingSpinner loadingSpinner;
   gfx::TexturePointer statsBackground;
   gfx::TexturePointer abilitiesBackground;
   gfx::TexturePointer entryBackground;
};

} // namespace ui
