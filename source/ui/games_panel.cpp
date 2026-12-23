#include "games_panel.h"

#include <algorithm>
#include <iterator>

#include "localization/names.h"
#include "localization/texts.h"
#include "ui/detail_view.h"
#include "ui/failure_message.h"
#include "ui/pokedex_entries.h"
#include "ui/theme.h"

namespace ui {

namespace {

constexpr SDL_FRect kPanelArea = DetailView::kPanelsArea;
constexpr float kPanelRadius = 10;
constexpr float kPadding = 20;
constexpr float kInnerLeft = kPanelArea.x + kPadding;
constexpr float kInnerWidth = kPanelArea.w - kPadding * 2;
constexpr float kTitleTop = 12;
constexpr float kTitleHeight = 26;
constexpr SDL_FRect kTitleArea = {kInnerLeft, kPanelArea.y + kTitleTop, kInnerWidth, kTitleHeight};

// The entry has the same place and the same size as in the detail.
constexpr SDL_FRect kEntryTextArea = DetailView::kEntryTextArea;
constexpr float kSeparatorHeight = 2;
constexpr float kSeparatorGap = 12;
constexpr SDL_FRect kSeparatorArea = {kInnerLeft,
                                      kEntryTextArea.y - kSeparatorGap - kSeparatorHeight,
                                      kInnerWidth, kSeparatorHeight};
constexpr float kGridTop = kPanelArea.y + 46;
constexpr float kGridHeight = kSeparatorArea.y - kSeparatorGap - kGridTop;

constexpr int kCellGap = 6;

// The more games there are, the smaller their cells are.
struct Grid {
   int columnCount;
   int rowCount;
   int cellHeight;
   gfx::FontSize fontSize;

   constexpr int cellCount() const { return columnCount * rowCount; }

   constexpr int cellWidth() const
   {
      return ((int)kInnerWidth - kCellGap * (columnCount - 1)) / columnCount;
   }

   constexpr int height() const { return (cellHeight + kCellGap) * rowCount - kCellGap; }
};
constexpr Grid kGrids[] = {
   {3, 5, 56, gfx::FontSize::Small},
   {4, 6, 56, gfx::FontSize::Tiny},
   {4, 10, 32, gfx::FontSize::Tiny},
};
// Pikachu is in all the games that have a Pokedex: 38.
constexpr size_t kMaximumCells = std::end(kGrids)[-1].cellCount();

constexpr bool fitInArea()
{
   for (const Grid &grid : kGrids) {
      if (grid.height() > kGridHeight) return false;
   }
   return true;
}
static_assert(fitInArea());

constexpr float kCellRadius = 12;
constexpr float kFocusWidth = 3;
constexpr float kTextPadding = 6;

int gridIndexFor(size_t cellCount)
{
   const auto grid = std::find_if(std::begin(kGrids), std::end(kGrids), [&](const Grid &candidate) {
      return (int)cellCount <= candidate.cellCount();
   });
   return (int)(grid - std::begin(kGrids));
}

// Returns the same cell when there is nothing in that direction.
int findNextCell(const input::Gamepad &gamepad, int cellIndex, int cellCount)
{
   using input::Action;
   const int columnCount = kGrids[gridIndexFor(cellCount)].columnCount;
   int column = cellIndex % columnCount;
   int row = cellIndex / columnCount;
   if (gamepad.isPressedOrRepeated(Action::MoveLeft)) --column;
   if (gamepad.isPressedOrRepeated(Action::MoveRight)) ++column;
   if (gamepad.isPressedOrRepeated(Action::MoveUp)) --row;
   if (gamepad.isPressedOrRepeated(Action::MoveDown)) ++row;

   const int lastRow = (cellCount - 1) / columnCount;
   if (column < 0 || column >= columnCount || row < 0 || row > lastRow) return cellIndex;
   return std::min(row * columnCount + column, cellCount - 1);
}

} // namespace

GamesPanel::GamesPanel(gfx::Renderer &targetRenderer, TouchButtons &screenButtons,
                       const Settings &userSettings, const api::DetailLoader &pokemonDetailLoader,
                       const PokemonSelection &pokemonSelection)
   : renderer(targetRenderer),
     touchButtons(screenButtons),
     settings(userSettings),
     detailLoader(pokemonDetailLoader),
     selection(pokemonSelection),
     loadingSpinner(targetRenderer),
     panelBackground(targetRenderer.createRoundedRect((int)kPanelArea.w, (int)kPanelArea.h,
                                                      kPanelRadius))
{
   static_assert(std::size(kGrids) == kGridCount);
   for (int gridIndex = 0; gridIndex < kGridCount; ++gridIndex) {
      const Grid &grid = kGrids[gridIndex];
      cellBackgrounds[gridIndex] =
         targetRenderer.createRoundedRect(grid.cellWidth(), grid.cellHeight, kCellRadius);
   }
}

void GamesPanel::update(const input::Gamepad &gamepad, std::string &chosenGame)
{
   const std::vector<Cell> cells = arrangeCells();
   if (cells.empty()) return;

   const api::PokedexEntry *shownEntry =
      findShownEntry(*detail(), settings.language(), chosenGame);
   const auto shownCell = std::find_if(cells.begin(), cells.end(), [&](const Cell &cell) {
      return cell.entry == shownEntry;
   });
   if (shownCell != cells.end()) {
      const int shownIndex = (int)(shownCell - cells.begin());
      const int nextIndex = findNextCell(gamepad, shownIndex, (int)cells.size());
      // Otherwise, the next Pokemon can still have the game that this one lacks.
      if (nextIndex != shownIndex) chosenGame = cells[nextIndex].entry->game;
   }
   for (const Cell &cell : cells) {
      if (gamepad.touchScreen().isTapped(cell.area)) chosenGame = cell.entry->game;
   }
}

const api::PokemonDetail *GamesPanel::detail() const
{
   return detailLoader.find(selection.selected().pokeApiName);
}

std::vector<GamesPanel::Cell> GamesPanel::arrangeCells() const
{
   if (!detail()) return {};
   std::vector<const api::PokedexEntry *> entries = findEntries(*detail(), settings.language());
   if (entries.size() > kMaximumCells) {
      entries.erase(entries.begin(), entries.end() - kMaximumCells);
   }

   const Grid &grid = kGrids[gridIndexFor(entries.size())];
   std::vector<Cell> cells;
   for (const api::PokedexEntry *entry : entries) {
      const int column = (int)cells.size() % grid.columnCount;
      const int row = (int)cells.size() / grid.columnCount;
      cells.push_back({entry,
                       {kInnerLeft + column * (grid.cellWidth() + kCellGap),
                        kGridTop + row * (grid.cellHeight + kCellGap), (float)grid.cellWidth(),
                        (float)grid.cellHeight}});
   }
   return cells;
}

void GamesPanel::draw(const std::string &chosenGame)
{
   renderer.drawTexture(panelBackground.get(), kPanelArea, kPanelColor);
   const localization::Language language = settings.language();
   const std::optional<api::LoadFailure> failure =
      detailLoader.failure(selection.selected().pokeApiName);
   if (!detail() && !failure) {
      loadingSpinner.drawWaiting(kPanelArea);
      return;
   }
   loadingSpinner.finishWaiting();
   if (detail()) {
      drawGames(chosenGame);
   } else {
      drawFailureMessage(renderer, touchButtons, *failure, language, kPanelArea);
   }
}

void GamesPanel::drawGames(const std::string &chosenGame)
{
   const localization::Language language = settings.language();
   renderer.drawText(texts::kChooseGame.in(language), kTitleArea, gfx::FontSize::Small,
                     kSecondaryTextColor);
   const api::PokedexEntry *shownEntry = findShownEntry(*detail(), language, chosenGame);
   if (!shownEntry) return;

   renderer.fillRect(kSeparatorArea, kTrackColor);
   renderer.drawParagraph(shownEntry->text.in(language), kEntryTextArea, gfx::FontSize::Medium,
                          kTextColor);
   const std::vector<Cell> cells = arrangeCells();
   const int gridIndex = gridIndexFor(cells.size());
   for (const Cell &cell : cells) drawCell(cell, gridIndex, cell.entry == shownEntry);
}

void GamesPanel::drawCell(const Cell &cell, int gridIndex, bool isChosen)
{
   SDL_Texture *background = cellBackgrounds[gridIndex].get();
   renderer.drawTexture(background, cell.area, isChosen ? kHighlightColor : kTrackColor);
   if (isChosen) {
      renderer.drawTexture(background, input::withMargin(cell.area, -kFocusWidth), kPanelColor);
   }
   const SDL_FRect textArea = {cell.area.x + kTextPadding, cell.area.y,
                               cell.area.w - kTextPadding * 2, cell.area.h};
   renderer.drawText(localization::gameName(cell.entry->game, settings.language()), textArea,
                     kGrids[gridIndex].fontSize, kTextColor, gfx::TextAlignment::Center);
}

} // namespace ui
