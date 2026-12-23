#include "list_screen.h"

#include <algorithm>
#include <cmath>

#include "localization/texts.h"
#include "ui/failure_message.h"
#include "ui/pokemon_labels.h"
#include "ui/screen_bars.h"
#include "ui/theme.h"

namespace ui {

namespace {

constexpr int kColumnCount = 6;
constexpr int kVisibleRowCount = 3;
constexpr int kCardGap = 12;
constexpr int kColumnWidth = PokemonCard::kWidth + kCardGap;
constexpr int kRowHeight = PokemonCard::kHeight + kCardGap;

constexpr int kGridHeight = kRowHeight * kVisibleRowCount;
static_assert(kHeaderHeight + kGridHeight == kFooterTop);
static_assert(kColumnWidth * kColumnCount - kCardGap == kContentWidth);
constexpr SDL_Rect kGridClipArea = {0, kHeaderHeight, gfx::kScreenWidth, kGridHeight};
constexpr SDL_FRect kGridTouchArea = {0, kHeaderHeight, gfx::kScreenWidth, kGridHeight};
constexpr float kFirstRowTop = kHeaderHeight + kCardGap / 2;

constexpr float kScrollBarWidth = 6;
constexpr float kScrollBarLeft = gfx::kScreenWidth - 28;
constexpr float kScrollBarMinimumHeight = 32;
constexpr SDL_FRect kScrollBarTrack = {kScrollBarLeft, kFirstRowTop, kScrollBarWidth,
                                       kGridHeight - kCardGap};
// The bar is too thin for a finger.
constexpr float kScrollBarTouchMargin = 24;

// Space on the right of the header for the position of the selected Pokemon.
constexpr float kPositionWidth = 148;
constexpr float kHeaderGap = 20;
// Between the name of the selected Pokemon and the controls.
constexpr float kFooterGap = 20;
constexpr SDL_FRect kStatusArea = {kContentLeft, 0, kContentWidth - kPositionWidth - kHeaderGap,
                                   kHeaderHeight};
// Puts the filters on the same baseline as the title, which has a bigger font.
constexpr float kFilterSummaryDrop = 6;

constexpr float kSpinnerTop = 260;
constexpr SDL_FRect kMessageArea = {kContentLeft, 380, kContentWidth, 40};
constexpr SDL_FRect kFailureArea = {kContentLeft, 0, kContentWidth, gfx::kScreenHeight};

Control musicControl(const Settings &settings, bool isButtonBusy)
{
   using namespace texts::controls;
   const input::Action action = input::Action::ToggleMusic;
   if (isButtonBusy) return {settings.isMusicOn() ? kStopMusicByTouch : kPlayMusicByTouch, action};
   return {settings.isMusicOn() ? kStopMusic : kPlayMusic, action};
}

std::vector<Control> availableControls(const Control &music)
{
   return {
      {texts::controls::kOpen, std::nullopt},
      {texts::controls::kFilters, input::Action::OpenFilters},
      {texts::controls::kPage, std::nullopt},
      music,
      {texts::controls::kLanguage, input::Action::ToggleLanguage},
   };
}

void addToSummary(std::string &summary, const std::string &item)
{
   if (!summary.empty()) summary += ", ";
   summary += item;
}

// "Generación 1, 3  +  Alola, Mega", or an empty text when nothing is marked.
std::string summarize(const PokemonFilter &filter, localization::Language language)
{
   std::string generations;
   for (int generationId = 1; generationId <= PokemonFilter::kGenerationCount; ++generationId) {
      if (filter.hasGeneration(generationId)) {
         addToSummary(generations, std::to_string(generationId));
      }
   }
   std::string forms;
   for (int groupIndex = 0; groupIndex < api::kFormGroupCount; ++groupIndex) {
      if (filter.hasForms(static_cast<api::FormGroup>(groupIndex))) {
         addToSummary(forms, texts::kFormLabels[groupIndex].in(language));
      }
   }
   if (generations.empty()) return forms;

   generations = texts::kGeneration.in(language) + (" " + generations);
   return forms.empty() ? generations : generations + "  +  " + forms;
}

} // namespace

ListScreen::ListScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &iconLoader,
                       TouchButtons &screenButtons, const Settings &userSettings,
                       api::PokemonCatalog &pokemonCatalog, PokemonSelection &pokemonSelection)
   : renderer(targetRenderer),
     textureLoader(iconLoader),
     touchButtons(screenButtons),
     settings(userSettings),
     catalog(pokemonCatalog),
     selection(pokemonSelection),
     pokemonCard(targetRenderer, iconLoader),
     loadingSpinner(targetRenderer),
     scroll(kRowHeight, kVisibleRowCount)
{
}

void ListScreen::open()
{
   scroll.setRowCount(rowCount());
   scroll.showRow(selectedRow());
   scroll.finish();
}

void ListScreen::update(input::Gamepad &gamepad, float elapsedSeconds)
{
   if (canRetry() && gamepad.isPressed(input::Action::Retry)) catalog.startLoading();
   if (selection.isEmpty()) return;

   scroll.setRowCount(rowCount());
   const int previousIndex = selection.index();
   handleNavigation(gamepad);
   const bool hasNavigated = selection.index() != previousIndex;
   const bool isTouched = handleTouch(gamepad);

   // The buttons move the selection and the list follows it. With the finger it is the opposite.
   const bool isMovedByFinger = isTouched || (scroll.isGliding() && !hasNavigated);
   if (!isMovedByFinger) scroll.showRow(selectedRow());
   if (!isTouched) scroll.update(elapsedSeconds);
   if (isMovedByFinger) selectVisibleRow();
}

bool ListScreen::canRetry() const
{
   return catalog.status() == api::CatalogStatus::Failed;
}

void ListScreen::handleNavigation(const input::Gamepad &gamepad)
{
   using input::Action;
   const bool isOnFirstRow = selectedRow() == 0;
   const bool isOnLastRow = selectedRow() == rowCount() - 1;

   if (gamepad.isPressedOrRepeated(Action::MoveLeft)) selection.select(selection.index() - 1);
   if (gamepad.isPressedOrRepeated(Action::MoveRight)) selection.select(selection.index() + 1);
   if (gamepad.isPressedOrRepeated(Action::MoveUp) && !isOnFirstRow) {
      selection.select(selection.index() - kColumnCount);
   }
   if (gamepad.isPressedOrRepeated(Action::MoveDown) && !isOnLastRow) {
      selection.select(selection.index() + kColumnCount);
   }
   if (gamepad.isPressedOrRepeated(Action::PreviousPage)) movePage(-1);
   if (gamepad.isPressedOrRepeated(Action::NextPage)) movePage(1);
}

void ListScreen::movePage(int pageCount)
{
   const int movedRows = pageCount * kVisibleRowCount;
   scroll.moveRows(movedRows);
   selection.select(selection.index() + movedRows * kColumnCount);
}

// Returns true while the finger is on the grid.
bool ListScreen::handleTouch(input::Gamepad &gamepad)
{
   const input::TouchScreen &touchScreen = gamepad.touchScreen();
   if (touchScreen.isStarted(kGridTouchArea)) {
      isScrollBarHeld =
         touchScreen.isStarted(input::withMargin(scrollBarThumb(), kScrollBarTouchMargin));
      isStoppingScroll = scroll.isGliding();
   }
   if (touchScreen.isHeld(kGridTouchArea)) {
      dragList(touchScreen.movement().y);
      return true;
   }
   if (touchScreen.isReleased(kGridTouchArea)) {
      scroll.release(isScrollBarHeld ? 0 : -touchScreen.speed().y);
   }
   if (touchScreen.isTapped(kGridTouchArea) && !isScrollBarHeld && !isStoppingScroll) {
      tapCard(touchScreen.startPoint(), gamepad);
   }
   isScrollBarHeld = false;
   return false;
}

// The rows move with the finger, and with the scroll bar they go the other way.
void ListScreen::dragList(float distance)
{
   if (!isScrollBarHeld) {
      scroll.drag(-distance);
      return;
   }
   const float freeTrackHeight = kScrollBarTrack.h - scrollBarThumb().h;
   scroll.drag(distance * scroll.maximumOffset() / freeTrackHeight);
}

// Half of the gap around each card also counts as part of it.
void ListScreen::tapCard(const SDL_FPoint &point, input::Gamepad &gamepad)
{
   const int column = (int)std::floor((point.x - kContentLeft + kCardGap / 2) / kColumnWidth);
   const int row = (int)((point.y - kHeaderHeight + scroll.offset()) / kRowHeight);
   const int pokemonIndex = row * kColumnCount + column;
   if (column < 0 || column >= kColumnCount || pokemonIndex >= selection.count()) return;

   selection.select(pokemonIndex);
   scroll.showRow(row);
   gamepad.press(input::Action::Open);
}

// Keeps the column of the selected Pokemon.
void ListScreen::selectVisibleRow()
{
   const int firstRow = scroll.firstRow();
   const int visibleRow = std::clamp(selectedRow(), firstRow, firstRow + kVisibleRowCount - 1);
   selection.select(selection.index() + (visibleRow - selectedRow()) * kColumnCount);
}

int ListScreen::rowCount() const
{
   return (selection.count() + kColumnCount - 1) / kColumnCount;
}

int ListScreen::selectedRow() const
{
   return selection.index() / kColumnCount;
}

// Empty when all the rows fit on the screen.
SDL_FRect ListScreen::scrollBarThumb() const
{
   if (scroll.maximumOffset() <= 0) return {};
   SDL_FRect thumb = kScrollBarTrack;
   thumb.h = std::max(thumb.h * kGridHeight / (scroll.maximumOffset() + kGridHeight),
                      kScrollBarMinimumHeight);
   thumb.y += (kScrollBarTrack.h - thumb.h) * scroll.offset() / scroll.maximumOffset();
   return thumb;
}

void ListScreen::draw()
{
   if (!selection.isLoaded()) {
      drawEmptyState();
      return;
   }
   // New texts are prepared in drawing order: the header and the footer must not wait for the grid.
   drawHeader();
   drawFooter();
   if (selection.isEmpty()) {
      renderer.drawText(texts::kNoMatches.in(settings.language()), kMessageArea,
                        gfx::FontSize::Large, kTextColor, gfx::TextAlignment::Center);
      return;
   }
   drawScrollBar();
   renderer.setClipArea(kGridClipArea);
   drawGrid();
   renderer.clearClipArea();
}

void ListScreen::drawEmptyState()
{
   const localization::Language language = settings.language();
   if (catalog.status() == api::CatalogStatus::Failed) {
      drawFailureMessage(renderer, touchButtons, catalog.failure(), language, kFailureArea);
      return;
   }
   loadingSpinner.draw((gfx::kScreenWidth - LoadingSpinner::kSize) / 2.0f, kSpinnerTop);
   renderer.drawText(texts::kLoadingList.in(language), kMessageArea, gfx::FontSize::Large,
                     kTextColor, gfx::TextAlignment::Center);
}

void ListScreen::drawGrid()
{
   const int scrolledPixels = (int)std::lround(scroll.offset());
   const int firstRow = scrolledPixels / kRowHeight;
   const int lastRow = std::min((scrolledPixels + kGridHeight - 1) / kRowHeight, rowCount() - 1);

   for (int row = firstRow; row <= lastRow; ++row) {
      drawRow(row, kFirstRowTop + row * kRowHeight - scrolledPixels);
   }
   requestIcons(lastRow + 1);
   requestIcons(firstRow - 1);
}

void ListScreen::drawRow(int row, float top)
{
   const int firstIndex = row * kColumnCount;
   const int endIndex = std::min(firstIndex + kColumnCount, selection.count());
   for (int pokemonIndex = firstIndex; pokemonIndex < endIndex; ++pokemonIndex) {
      const float left = kContentLeft + (pokemonIndex - firstIndex) * kColumnWidth;
      const bool isSelected = pokemonIndex == selection.index();
      pokemonCard.draw(selection.at(pokemonIndex), settings.language(), left, top, isSelected);
   }
}

void ListScreen::requestIcons(int row)
{
   if (row < 0 || row >= rowCount()) return;
   const int firstIndex = row * kColumnCount;
   const int endIndex = std::min(firstIndex + kColumnCount, selection.count());
   for (int pokemonIndex = firstIndex; pokemonIndex < endIndex; ++pokemonIndex) {
      textureLoader.find(selection.at(pokemonIndex).iconUrl);
   }
}

void ListScreen::drawScrollBar()
{
   if (scroll.maximumOffset() <= 0) return;
   renderer.fillRect(kScrollBarTrack, kPanelColor);
   renderer.fillRect(scrollBarThumb(), isScrollBarHeld ? kTextColor : kSecondaryTextColor);
}

void ListScreen::drawHeader()
{
   const localization::Language language = settings.language();
   drawHeaderBar(renderer, positionOf(selection));
   const float titleWidth = renderer.drawText(texts::kListTitle.in(language), kHeaderContentArea,
                                              gfx::FontSize::Large, kTextColor);
   const float statusWidth = drawStatus();

   SDL_FRect summaryArea = kStatusArea;
   summaryArea.x += titleWidth + kHeaderGap;
   summaryArea.y += kFilterSummaryDrop;
   summaryArea.w -= titleWidth + statusWidth + kHeaderGap * 2;
   renderer.drawText(summarize(selection.filter(), language), summaryArea, gfx::FontSize::Small,
                     kSecondaryTextColor);
}

// Returns the drawn width.
float ListScreen::drawStatus()
{
   const localization::Language language = settings.language();
   const api::CatalogStatus status = catalog.status();
   if (status == api::CatalogStatus::Loading) {
      return renderer.drawText(texts::kUpdatingList.in(language), kStatusArea,
                               gfx::FontSize::Small, kSecondaryTextColor,
                               gfx::TextAlignment::Right);
   }
   if (status == api::CatalogStatus::Failed) {
      return touchButtons.draw({{texts::kSavedList, input::Action::Retry}}, language, kStatusArea,
                               gfx::TextAlignment::Right, kWarningColor);
   }
   return 0;
}

void ListScreen::drawFooter()
{
   const localization::Language language = settings.language();
   const Control music = musicControl(settings, canRetry());
   const float controlsWidth =
      drawFooterBar(renderer, touchButtons, availableControls(music), language);
   if (selection.isEmpty()) return;

   SDL_FRect nameArea = kFooterContentArea;
   nameArea.w -= controlsWidth + kFooterGap;
   const api::PokemonSummary &pokemon = selection.selected();
   renderer.drawText(formatNumber(pokemon.number) + "  " + pokemon.fullName.in(language),
                     nameArea, gfx::FontSize::Medium, kTextColor);
}

} // namespace ui
