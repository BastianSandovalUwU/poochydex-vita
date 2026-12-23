#include "evolution_panel.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "localization/texts.h"
#include "ui/detail_view.h"
#include "ui/evolution_label.h"
#include "ui/failure_message.h"
#include "ui/theme.h"

namespace ui {

namespace {

constexpr SDL_FRect kPanelArea = DetailView::kPanelsArea;
constexpr float kPanelRadius = 10;
constexpr float kPadding = 20;
constexpr float kTitleTop = 12;
constexpr float kTitleHeight = 26;
constexpr SDL_FRect kTitleArea = {kPanelArea.x + kPadding, kPanelArea.y + kTitleTop,
                                  kPanelArea.w - kPadding * 2, kTitleHeight};
constexpr float kFamilyTop = 44;
constexpr float kFamilyBottom = 8;
constexpr SDL_FRect kFamilyArea = {kPanelArea.x, kPanelArea.y + kFamilyTop, kPanelArea.w,
                                   kPanelArea.h - kFamilyTop - kFamilyBottom};
constexpr float kNoticeHeight = 50;

constexpr int kCellWidth = 224;
constexpr int kColumnGap = 32;

// The more rows a family has, the smaller its cells are.
struct CellSize {
   int maximumRows;
   int height;
   float conditionHeight;
   // In a low cell, it leaves more room for the icon than the name below it.
   bool isNameBesideIcon;
};
constexpr CellSize kCellSizes[] = {{2, 264, 90, false}, {3, 176, 47, false}, {4, 132, 47, true}};
constexpr int kMaximumRows = 4;

constexpr bool fitInArea()
{
   for (const CellSize &size : kCellSizes) {
      if (size.height * size.maximumRows > kFamilyArea.h) return false;
   }
   return true;
}
static_assert(fitInArea());

constexpr float kCellMargin = 4;
constexpr float kCellRadius = 12;
constexpr float kFocusWidth = 4;
constexpr float kCellPadding = 4;
constexpr float kNameHeight = 28;
constexpr float kIconGap = 4;
constexpr const char *kArrow = "→";

SDL_FPoint centerOf(const SDL_FRect &area)
{
   return {area.x + area.w / 2, area.y + area.h / 2};
}

// Where each member goes, counting in columns and rows.
struct Arrangement {
   std::vector<int> columns;
   std::vector<float> rows;
   int columnCount = 1;
   int rowCount = 0;
};

// The ones that do not evolve have a row each, and the others are centered on their evolutions.
Arrangement arrangeInRows(const api::EvolutionFamily &family)
{
   const int memberCount = (int)family.size();
   std::vector<int> firstEvolution(memberCount, -1);
   std::vector<int> lastEvolution(memberCount, -1);
   Arrangement arrangement;
   arrangement.columns.resize(memberCount);
   arrangement.rows.resize(memberCount);
   for (int memberIndex = 0; memberIndex < memberCount; ++memberIndex) {
      const int parentIndex = family[memberIndex].parentIndex;
      if (parentIndex < 0) continue;
      arrangement.columns[memberIndex] = arrangement.columns[parentIndex] + 1;
      arrangement.columnCount =
         std::max(arrangement.columnCount, arrangement.columns[memberIndex] + 1);
      if (firstEvolution[parentIndex] < 0) firstEvolution[parentIndex] = memberIndex;
      lastEvolution[parentIndex] = memberIndex;
   }
   for (int memberIndex = 0; memberIndex < memberCount; ++memberIndex) {
      if (firstEvolution[memberIndex] < 0) {
         arrangement.rows[memberIndex] = (float)arrangement.rowCount++;
      }
   }
   for (int memberIndex = memberCount - 1; memberIndex >= 0; --memberIndex) {
      if (firstEvolution[memberIndex] < 0) continue;
      arrangement.rows[memberIndex] = (arrangement.rows[firstEvolution[memberIndex]] +
                                       arrangement.rows[lastEvolution[memberIndex]]) / 2;
   }
   return arrangement;
}

// Eevee has eight evolutions, which need two columns.
void splitLongColumn(Arrangement &arrangement)
{
   if (arrangement.columnCount != 2 || arrangement.rowCount <= kMaximumRows) return;
   for (size_t memberIndex = 0; memberIndex < arrangement.rows.size(); ++memberIndex) {
      float &row = arrangement.rows[memberIndex];
      int &column = arrangement.columns[memberIndex];
      if (column == 0) {
         row = (kMaximumRows - 1) / 2.0f;
         continue;
      }
      column += (int)row / kMaximumRows;
      row = (float)((int)row % kMaximumRows);
      arrangement.columnCount = std::max(arrangement.columnCount, column + 1);
   }
   arrangement.rowCount = kMaximumRows;
}

bool hasEvolutions(const api::EvolutionFamily &family)
{
   return std::any_of(family.begin(), family.end(), [](const api::EvolutionMember &member) {
      return member.method.has_value();
   });
}

int cellSizeFor(int rowCount)
{
   int sizeIndex = 0;
   while (sizeIndex < (int)std::size(kCellSizes) - 1 &&
          rowCount > kCellSizes[sizeIndex].maximumRows) {
      ++sizeIndex;
   }
   return sizeIndex;
}

} // namespace

EvolutionPanel::EvolutionPanel(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
                               TouchButtons &screenButtons, const Settings &userSettings,
                               api::EvolutionLoader &evolutionFamilyLoader,
                               const PokemonSelection &pokemonSelection)
   : renderer(targetRenderer),
     textureLoader(imageLoader),
     touchButtons(screenButtons),
     settings(userSettings),
     evolutionLoader(evolutionFamilyLoader),
     selection(pokemonSelection),
     loadingSpinner(targetRenderer),
     panelBackground(targetRenderer.createRoundedRect((int)kPanelArea.w, (int)kPanelArea.h,
                                                      kPanelRadius))
{
   static_assert(std::size(kCellSizes) == kCellSizeCount);
   for (int sizeIndex = 0; sizeIndex < kCellSizeCount; ++sizeIndex) {
      cellBackgrounds[sizeIndex] = targetRenderer.createRoundedRect(
         kCellWidth, kCellSizes[sizeIndex].height, kCellRadius);
   }
}

void EvolutionPanel::open()
{
   focused = selection.selected().number;
   evolutionLoader.request(focused);
}

void EvolutionPanel::update(input::Gamepad &gamepad)
{
   using input::Action;
   const std::vector<Cell> cells = arrangeCells();
   if (gamepad.isPressedOrRepeated(Action::MoveLeft)) moveFocus(cells, -1, 0);
   if (gamepad.isPressedOrRepeated(Action::MoveRight)) moveFocus(cells, 1, 0);
   if (gamepad.isPressedOrRepeated(Action::MoveUp)) moveFocus(cells, 0, -1);
   if (gamepad.isPressedOrRepeated(Action::MoveDown)) moveFocus(cells, 0, 1);

   const input::TouchScreen &touchScreen = gamepad.touchScreen();
   for (const Cell &cell : cells) {
      const bool isTapped = touchScreen.isTapped(cell.area);
      if (isTapped || touchScreen.isPressed(cell.area)) focused = cell.pokemon->number;
      if (isTapped) gamepad.press(Action::Open);
   }
}

int EvolutionPanel::focusedNumber() const
{
   return focused;
}

const api::EvolutionFamily *EvolutionPanel::family() const
{
   return evolutionLoader.find(selection.selected().number);
}

std::vector<EvolutionPanel::Cell> EvolutionPanel::arrangeCells() const
{
   std::vector<Cell> cells;
   const api::EvolutionFamily *members = family();
   if (!members) return cells;

   Arrangement arrangement = arrangeInRows(*members);
   splitLongColumn(arrangement);
   // Without evolutions, there is a notice below the last row.
   const int sizeIndex = cellSizeFor(arrangement.rowCount + (hasEvolutions(*members) ? 0 : 1));
   const int height = kCellSizes[sizeIndex].height;
   const float width =
      (float)((kCellWidth + kColumnGap) * arrangement.columnCount - kColumnGap);
   const float left = kFamilyArea.x + (kFamilyArea.w - width) / 2;
   const float top = kFamilyArea.y + (kFamilyArea.h - height * arrangement.rowCount) / 2;
   for (size_t memberIndex = 0; memberIndex < members->size(); ++memberIndex) {
      const api::EvolutionMember &member = (*members)[memberIndex];
      // PokeAPI can have it before the list does.
      const api::PokemonSummary *pokemon = selection.species(member.number);
      if (!pokemon) continue;
      const int column = arrangement.columns[memberIndex];
      const SDL_FRect area = {left + column * (kCellWidth + kColumnGap),
                              top + arrangement.rows[memberIndex] * height, kCellWidth,
                              (float)height};
      const bool isNextToParent =
         member.parentIndex >= 0 && arrangement.columns[member.parentIndex] == column - 1;
      cells.push_back(
         {pokemon, member.method ? &*member.method : nullptr, area, sizeIndex,
          isNextToParent});
   }
   return cells;
}

// To the closest one in that direction, as long as it is not too far to the sides.
void EvolutionPanel::moveFocus(const std::vector<Cell> &cells, float horizontalStep,
                               float verticalStep)
{
   const auto focusedCell = std::find_if(cells.begin(), cells.end(), [this](const Cell &cell) {
      return cell.pokemon->number == focused;
   });
   if (focusedCell == cells.end()) return;

   const SDL_FPoint start = centerOf(focusedCell->area);
   float shortestDistance = 0;
   for (const Cell &cell : cells) {
      const SDL_FPoint center = centerOf(cell.area);
      const float horizontalDistance = center.x - start.x;
      const float verticalDistance = center.y - start.y;
      const float advance = horizontalDistance * horizontalStep + verticalDistance * verticalStep;
      const float deviation = std::fabs(horizontalDistance * verticalStep) +
                              std::fabs(verticalDistance * horizontalStep);
      if (advance <= 0 || deviation > advance) continue;
      const float distance = advance + deviation;
      if (shortestDistance > 0 && distance >= shortestDistance) continue;
      shortestDistance = distance;
      focused = cell.pokemon->number;
   }
}

void EvolutionPanel::draw()
{
   const localization::Language language = settings.language();
   renderer.drawTexture(panelBackground.get(), kPanelArea, kPanelColor);
   renderer.drawText(texts::kEvolutionChain.in(language), kTitleArea, gfx::FontSize::Small,
                     kSecondaryTextColor);

   const std::optional<api::LoadFailure> failure =
      evolutionLoader.failure(selection.selected().number);
   if (!family() && !failure) {
      loadingSpinner.drawWaiting(kFamilyArea);
      return;
   }
   loadingSpinner.finishWaiting();
   if (failure) {
      drawFailureMessage(renderer, touchButtons, *failure, language, kFamilyArea);
   } else {
      drawFamily(arrangeCells());
   }
}

void EvolutionPanel::drawFamily(const std::vector<Cell> &cells)
{
   for (const Cell &cell : cells) drawCell(cell);
   if (hasEvolutions(*family()) || cells.empty()) return;

   const SDL_FRect &lastArea = cells.back().area;
   renderer.drawText(texts::kNoEvolutions.in(settings.language()),
                     {kFamilyArea.x, lastArea.y + lastArea.h, kFamilyArea.w, kNoticeHeight},
                     gfx::FontSize::Medium, kSecondaryTextColor, gfx::TextAlignment::Center);
}

void EvolutionPanel::drawCell(const Cell &cell)
{
   const localization::Language language = settings.language();
   SDL_Texture *background = cellBackgrounds[cell.sizeIndex].get();
   const bool isSelected = cell.pokemon->number == selection.selected().number;
   SDL_FRect area = input::withMargin(cell.area, -kCellMargin);
   if (cell.pokemon->number == focused) {
      renderer.drawTexture(background, area, kHighlightColor);
      renderer.drawTexture(background, input::withMargin(area, -kFocusWidth), kPanelColor);
   }
   area = input::withMargin(area, -kFocusWidth);
   if (isSelected) renderer.drawTexture(background, area, kTrackColor);

   const CellSize &size = kCellSizes[cell.sizeIndex];
   area = {area.x + kCellPadding, area.y, area.w - kCellPadding * 2, area.h - size.conditionHeight};
   if (size.isNameBesideIcon) {
      drawNameBesideIcon(*cell.pokemon, area);
   } else {
      drawNameBelowIcon(*cell.pokemon, area);
   }
   if (!cell.method) return;

   renderer.drawParagraph(describeEvolution(*cell.method, language),
                          {area.x, area.y + area.h, area.w, size.conditionHeight},
                          gfx::FontSize::Small, kSecondaryTextColor, gfx::TextAlignment::Center);
   if (!cell.hasArrow) return;
   renderer.drawText(kArrow, {cell.area.x - kColumnGap, cell.area.y, kColumnGap, cell.area.h},
                     gfx::FontSize::Medium, kSecondaryTextColor, gfx::TextAlignment::Center);
}

void EvolutionPanel::drawNameBelowIcon(const api::PokemonSummary &pokemon, const SDL_FRect &area)
{
   const float iconSize = area.h - kNameHeight;
   renderer.drawTexture(textureLoader.find(pokemon.iconUrl),
                        {area.x + (area.w - iconSize) / 2, area.y, iconSize, iconSize});
   renderer.drawText(pokemon.name.in(settings.language()),
                     {area.x, area.y + iconSize, area.w, kNameHeight}, gfx::FontSize::Medium,
                     kTextColor, gfx::TextAlignment::Center);
}

void EvolutionPanel::drawNameBesideIcon(const api::PokemonSummary &pokemon, const SDL_FRect &area)
{
   const std::string &name = pokemon.name.in(settings.language());
   const float nameWidth = renderer.measureText(name, gfx::FontSize::Medium);
   // Its text is not ready yet, and the position of the icon depends on it.
   if (nameWidth == 0) return;

   const float iconSize = area.h;
   const float iconLeft = area.x + (area.w - iconSize - kIconGap - nameWidth) / 2;
   renderer.drawTexture(textureLoader.find(pokemon.iconUrl),
                        {iconLeft, area.y, iconSize, iconSize});
   // The width it was measured with, so that the text is prepared only once.
   renderer.drawText(name, {iconLeft + iconSize + kIconGap, area.y, gfx::kScreenWidth, area.h},
                     gfx::FontSize::Medium, kTextColor);
}

} // namespace ui
