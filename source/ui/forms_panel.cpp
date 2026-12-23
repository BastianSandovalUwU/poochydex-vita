#include "forms_panel.h"

#include <algorithm>
#include <iterator>

#include "localization/texts.h"
#include "ui/detail_view.h"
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
constexpr float kGridTop = 46;
constexpr float kGridBottom = 12;
constexpr SDL_FRect kGridArea = {kPanelArea.x + kPadding, kPanelArea.y + kGridTop,
                                 kPanelArea.w - kPadding * 2,
                                 kPanelArea.h - kGridTop - kGridBottom};
constexpr int kCellGap = 8;

// The more forms a species has, the smaller its cells are. The names can take two lines.
struct Grid {
   int columnCount;
   int rowCount;
   int cellHeight;
   gfx::FontSize fontSize;
   float nameHeight;

   constexpr int cellCount() const { return columnCount * rowCount; }

   constexpr int cellWidth() const
   {
      return ((int)kGridArea.w - kCellGap * (columnCount - 1)) / columnCount;
   }

   constexpr int height() const { return (cellHeight + kCellGap) * rowCount - kCellGap; }
};
constexpr Grid kGrids[] = {
   {2, 1, 256, gfx::FontSize::Medium, 68}, {3, 1, 256, gfx::FontSize::Medium, 68},
   {2, 2, 256, gfx::FontSize::Medium, 68}, {3, 2, 256, gfx::FontSize::Medium, 68},
   {4, 2, 256, gfx::FontSize::Medium, 68}, {4, 3, 168, gfx::FontSize::Small, 56},
};
// Pikachu is the one that has the most forms, 10 with its usual one.
constexpr size_t kMaximumCells = std::end(kGrids)[-1].cellCount();

constexpr bool fitInArea()
{
   for (const Grid &grid : kGrids) {
      if (grid.height() > kGridArea.h) return false;
   }
   return true;
}
static_assert(fitInArea());

constexpr float kCellRadius = 12;
constexpr float kFocusWidth = 4;
constexpr float kTextPadding = 4;
// The icon has 128 pixels: any bigger it would look blurry.
constexpr float kMaximumIconSize = 128;

int gridIndexFor(size_t cellCount)
{
   const auto grid = std::find_if(std::begin(kGrids), std::end(kGrids), [&](const Grid &candidate) {
      return (int)cellCount <= candidate.cellCount();
   });
   return (int)(grid - std::begin(kGrids));
}

} // namespace

FormsPanel::FormsPanel(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
                       const Settings &userSettings, const PokemonSelection &pokemonSelection)
   : renderer(targetRenderer),
     textureLoader(imageLoader),
     settings(userSettings),
     selection(pokemonSelection),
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

void FormsPanel::open()
{
   focused = selection.selected().pokeApiName;
}

void FormsPanel::update(input::Gamepad &gamepad)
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
      if (isTapped || touchScreen.isPressed(cell.area)) focused = cell.pokemon->pokeApiName;
      if (isTapped) gamepad.press(Action::Open);
   }
}

const std::string &FormsPanel::focusedName() const
{
   return focused;
}

// The last row can have fewer cells than the others, and is centered.
std::vector<FormsPanel::Cell> FormsPanel::arrangeCells() const
{
   std::vector<const api::PokemonSummary *> forms =
      selection.formsOf(selection.selected().number);
   if (forms.size() > kMaximumCells) forms.resize(kMaximumCells);

   const int formCount = (int)forms.size();
   const Grid &grid = kGrids[gridIndexFor(forms.size())];
   const float columnStep = (float)(grid.cellWidth() + kCellGap);
   const float top = kGridArea.y + (kGridArea.h - grid.height()) / 2;

   std::vector<Cell> cells;
   for (int formIndex = 0; formIndex < formCount; ++formIndex) {
      const int column = formIndex % grid.columnCount;
      const int row = formIndex / grid.columnCount;
      const int rowCells = std::min(grid.columnCount, formCount - row * grid.columnCount);
      const float rowLeft =
         kGridArea.x + (kGridArea.w - columnStep * rowCells + kCellGap) / 2;
      cells.push_back({forms[formIndex],
                       {rowLeft + column * columnStep,
                        top + row * (grid.cellHeight + kCellGap), (float)grid.cellWidth(),
                        (float)grid.cellHeight}});
   }
   return cells;
}

void FormsPanel::moveFocus(const std::vector<Cell> &cells, int horizontalStep, int verticalStep)
{
   const auto focusedCell = std::find_if(cells.begin(), cells.end(), [this](const Cell &cell) {
      return cell.pokemon->pokeApiName == focused;
   });
   if (focusedCell == cells.end()) return;

   const int cellCount = (int)cells.size();
   const int columnCount = kGrids[gridIndexFor(cells.size())].columnCount;
   const int focusedIndex = (int)(focusedCell - cells.begin());
   const int column = focusedIndex % columnCount + horizontalStep;
   const int row = focusedIndex / columnCount + verticalStep;
   const int lastRow = (cellCount - 1) / columnCount;
   if (column < 0 || column >= columnCount || row < 0 || row > lastRow) return;
   focused = cells[std::min(row * columnCount + column, cellCount - 1)].pokemon->pokeApiName;
}

void FormsPanel::draw()
{
   renderer.drawTexture(panelBackground.get(), kPanelArea, kPanelColor);
   renderer.drawText(texts::kForms.in(settings.language()), kTitleArea, gfx::FontSize::Small,
                     kSecondaryTextColor);
   const std::vector<Cell> cells = arrangeCells();
   const int gridIndex = gridIndexFor(cells.size());
   for (const Cell &cell : cells) drawCell(cell, gridIndex);
}

void FormsPanel::drawCell(const Cell &cell, int gridIndex)
{
   SDL_Texture *background = cellBackgrounds[gridIndex].get();
   const std::string &pokeApiName = cell.pokemon->pokeApiName;
   const SDL_FRect area = input::withMargin(cell.area, -kFocusWidth);
   if (pokeApiName == focused) {
      renderer.drawTexture(background, cell.area, kHighlightColor);
      renderer.drawTexture(background, area, kPanelColor);
   }
   if (pokeApiName == selection.selected().pokeApiName) {
      renderer.drawTexture(background, area, kTrackColor);
   }

   const Grid &grid = kGrids[gridIndex];
   const float pictureHeight = area.h - grid.nameHeight;
   drawPicture(*cell.pokemon, {area.x, area.y, area.w, pictureHeight});
   renderer.drawParagraph(cell.pokemon->fullName.in(settings.language()),
                          {area.x + kTextPadding, area.y + pictureHeight,
                           area.w - kTextPadding * 2, grid.nameHeight},
                          grid.fontSize, kTextColor, gfx::TextAlignment::Center);
}

void FormsPanel::drawPicture(const api::PokemonSummary &pokemon, const SDL_FRect &area)
{
   float size = std::min(area.w, area.h);
   SDL_Texture *picture = textureLoader.find(pokemon.homeUrl);
   if (!picture) {
      picture = textureLoader.find(pokemon.iconUrl);
      size = std::min(size, kMaximumIconSize);
   }
   renderer.drawTexture(picture, {area.x + (area.w - size) / 2, area.y + (area.h - size) / 2,
                                  size, size});
}

} // namespace ui
