#include "filter_panel.h"

#include <iterator>

#include "localization/texts.h"
#include "ui/form_colors.h"
#include "ui/theme.h"

namespace ui {

namespace {

// First the generations and, below them, the forms.
constexpr int kColumnCount = 3;
constexpr int kGenerationCount = PokemonFilter::kGenerationCount;
constexpr int kGenerationRowCount = kGenerationCount / kColumnCount;
constexpr int kButtonCount = kGenerationCount + api::kFormGroupCount;
constexpr int kRowCount = kButtonCount / kColumnCount;
constexpr int kButtonWidth = 250;
constexpr int kButtonHeight = 52;
constexpr int kButtonGap = 16;
constexpr int kSectionGap = 40;
constexpr float kButtonRadius = kButtonHeight / 2.0f;
constexpr float kButtonPadding = 12;
constexpr int kFocusWidth = 5;

constexpr int kPadding = 36;
constexpr int kTitleHeight = 84;
constexpr int kControlsHeight = 64;
constexpr float kPanelRadius = 18;
constexpr int kPanelWidth =
   kPadding * 2 + (kButtonWidth + kButtonGap) * kColumnCount - kButtonGap;
constexpr int kPanelHeight = kTitleHeight + (kButtonHeight + kButtonGap) * (kRowCount - 2) +
                             kButtonHeight * 2 + kSectionGap + kControlsHeight;
constexpr int kPanelLeft = (gfx::kScreenWidth - kPanelWidth) / 2;
constexpr int kPanelTop = (gfx::kScreenHeight - kPanelHeight) / 2;

constexpr int kInnerLeft = kPanelLeft + kPadding;
constexpr int kInnerWidth = kPanelWidth - kPadding * 2;
constexpr int kButtonsTop = kPanelTop + kTitleHeight;
constexpr SDL_FRect kPanelArea = {kPanelLeft, kPanelTop, kPanelWidth, kPanelHeight};
constexpr SDL_FRect kTitleArea = {kInnerLeft, kPanelTop, kInnerWidth, kTitleHeight};
constexpr int kFormsTop =
   kButtonsTop + (kButtonHeight + kButtonGap) * kGenerationRowCount - kButtonGap + kSectionGap;
constexpr SDL_FRect kNoticeArea = {kInnerLeft, kFormsTop - kSectionGap, kInnerWidth, kSectionGap};
constexpr SDL_FRect kControlsArea = {kInnerLeft, kPanelTop + kPanelHeight - kControlsHeight,
                                     kInnerWidth, kControlsHeight};
constexpr SDL_FRect kScreenArea = {0, 0, gfx::kScreenWidth, gfx::kScreenHeight};
const std::vector<Control> kControls = {
   {texts::controls::kMarkFilter, std::nullopt},
   {texts::controls::kClearFilters, input::Action::ClearFilters},
   {texts::controls::kClose, input::Action::Back},
};

// Darkens the list, which stays visible around the panel.
constexpr SDL_Color kShadeColor = {0x0b, 0x0e, 0x16, 0xb0};

struct GenerationColors {
   SDL_Color left;
   SDL_Color right;
   SDL_Color leftText;
   SDL_Color rightText;
};

// Two games of each generation, with the colors they have in the web app. The text is black or
// white, whichever is easier to read.
constexpr GenerationColors kGenerationColors[] = {
   {{0xff, 0x00, 0x00, 0xff}, {0x00, 0x00, 0xff, 0xff}, gfx::kWhite, gfx::kWhite},
   {{0xff, 0xd7, 0x00, 0xff}, {0xc0, 0xc0, 0xc0, 0xff}, gfx::kBlack, gfx::kBlack},
   {{0xe0, 0x11, 0x5f, 0xff}, {0x00, 0x00, 0xff, 0xff}, gfx::kWhite, gfx::kWhite},
   {{0xb9, 0xf2, 0xff, 0xff}, {0xfe, 0xe7, 0xf0, 0xff}, gfx::kBlack, gfx::kBlack},
   {{0x00, 0x00, 0x00, 0xff}, {0xff, 0xff, 0xff, 0xff}, gfx::kWhite, gfx::kBlack},
   {{0x00, 0xbf, 0xff, 0xff}, {0xff, 0x14, 0x93, 0xff}, gfx::kBlack, gfx::kBlack},
   {{0xff, 0xa5, 0x00, 0xff}, {0x93, 0x70, 0xdb, 0xff}, gfx::kBlack, gfx::kBlack},
   {{0x41, 0x69, 0xe1, 0xff}, {0xff, 0x63, 0x47, 0xff}, gfx::kBlack, gfx::kBlack},
   {{0x9e, 0x2a, 0x22, 0xff}, {0x55, 0x22, 0x77, 0xff}, gfx::kWhite, gfx::kWhite},
};
static_assert(std::size(kGenerationColors) == kGenerationCount);
static_assert(std::size(texts::kFormFilters) == api::kFormGroupCount);

bool isGenerationButton(int buttonIndex)
{
   return buttonIndex < kGenerationCount;
}

int generationOf(int buttonIndex)
{
   return buttonIndex + 1;
}

api::FormGroup formGroupOf(int buttonIndex)
{
   return static_cast<api::FormGroup>(buttonIndex - kGenerationCount);
}

SDL_Rect areaOf(int buttonIndex)
{
   const bool isGeneration = isGenerationButton(buttonIndex);
   const int sectionTop = isGeneration ? kButtonsTop : kFormsTop;
   const int indexInSection = isGeneration ? buttonIndex : buttonIndex - kGenerationCount;
   const int column = indexInSection % kColumnCount;
   const int row = indexInSection / kColumnCount;
   return {kInnerLeft + column * (kButtonWidth + kButtonGap),
           sectionTop + row * (kButtonHeight + kButtonGap), kButtonWidth, kButtonHeight};
}

SDL_FRect toFloatArea(const SDL_Rect &area)
{
   return {(float)area.x, (float)area.y, (float)area.w, (float)area.h};
}

// Half of the gap around the button also counts as part of it.
SDL_FRect touchAreaOf(int buttonIndex)
{
   return input::withMargin(toFloatArea(areaOf(buttonIndex)), kButtonGap / 2);
}

} // namespace

FilterPanel::FilterPanel(gfx::Renderer &targetRenderer, TouchButtons &screenButtons,
                         const Settings &userSettings, const api::PokemonCatalog &pokemonCatalog,
                         PokemonSelection &pokemonSelection)
   : renderer(targetRenderer),
     touchButtons(screenButtons),
     settings(userSettings),
     catalog(pokemonCatalog),
     selection(pokemonSelection),
     panelBackground(targetRenderer.createRoundedRect(kPanelWidth, kPanelHeight, kPanelRadius)),
     buttonBackground(
        targetRenderer.createRoundedRect(kButtonWidth, kButtonHeight, kButtonRadius)),
     focusBackground(targetRenderer.createRoundedRect(kButtonWidth + kFocusWidth * 2,
                                                      kButtonHeight + kFocusWidth * 2,
                                                      kButtonRadius + kFocusWidth))
{
}

void FilterPanel::update(input::Gamepad &gamepad)
{
   using input::Action;
   moveFocus(gamepad);
   handleTouch(gamepad);
   if (gamepad.isPressed(Action::MarkFilter)) toggleFocusedButton();
   if (gamepad.isPressed(Action::ClearFilters)) selection.setFilter({});
}

void FilterPanel::moveFocus(const input::Gamepad &gamepad)
{
   using input::Action;
   const int column = focusedButton % kColumnCount;
   const int row = focusedButton / kColumnCount;
   if (gamepad.isPressedOrRepeated(Action::MoveLeft) && column > 0) --focusedButton;
   if (gamepad.isPressedOrRepeated(Action::MoveRight) && column < kColumnCount - 1) {
      ++focusedButton;
   }
   if (gamepad.isPressedOrRepeated(Action::MoveUp) && row > 0) focusedButton -= kColumnCount;
   if (gamepad.isPressedOrRepeated(Action::MoveDown) && row < kRowCount - 1) {
      focusedButton += kColumnCount;
   }
}

void FilterPanel::handleTouch(input::Gamepad &gamepad)
{
   const input::TouchScreen &touchScreen = gamepad.touchScreen();
   for (int buttonIndex = 0; buttonIndex < kButtonCount; ++buttonIndex) {
      const SDL_FRect touchArea = touchAreaOf(buttonIndex);
      const bool isTapped = touchScreen.isTapped(touchArea);
      if (isTapped || touchScreen.isPressed(touchArea)) focusedButton = buttonIndex;
      if (isTapped) gamepad.press(input::Action::MarkFilter);
   }
   const bool isOutsideTapped =
      touchScreen.isTapped(kScreenArea) && !touchScreen.isTapped(kPanelArea);
   if (isOutsideTapped) gamepad.press(input::Action::Back);
}

void FilterPanel::toggleFocusedButton()
{
   PokemonFilter filter = selection.filter();
   if (isGenerationButton(focusedButton)) {
      filter.toggleGeneration(generationOf(focusedButton));
   } else {
      filter.toggleForms(formGroupOf(focusedButton));
   }
   selection.setFilter(filter);
}

void FilterPanel::draw()
{
   const localization::Language language = settings.language();
   // The panel covers the controls of the list.
   touchButtons.clear();
   renderer.fillRect(kScreenArea, kShadeColor);
   renderer.drawTexture(panelBackground.get(), kPanelArea, kPanelColor);
   renderer.drawText(texts::kFilterTitle.in(language), kTitleArea, gfx::FontSize::Large,
                     kTextColor);
   renderer.drawText(std::to_string(selection.count()) + " " + texts::kPokemon.in(language),
                     kTitleArea, gfx::FontSize::Medium, kTextColor, gfx::TextAlignment::Right);

   for (int buttonIndex = 0; buttonIndex < kButtonCount; ++buttonIndex) {
      const SDL_Rect area = areaOf(buttonIndex);
      if (buttonIndex == focusedButton) drawFocus(toFloatArea(area));
      if (isGenerationButton(buttonIndex)) {
         drawGenerationButton(generationOf(buttonIndex), area);
      } else {
         drawFormButton(formGroupOf(buttonIndex), area);
      }
   }

   const bool haveFormsFailed =
      catalog.status() == api::CatalogStatus::Failed && !selection.hasForms();
   if (haveFormsFailed) {
      renderer.drawText(texts::kFormsNotLoaded.in(language), kNoticeArea, gfx::FontSize::Small,
                        kWarningColor, gfx::TextAlignment::Center);
   }
   touchButtons.draw(kControls, language, kControlsArea, gfx::TextAlignment::Center);
}

void FilterPanel::drawFocus(const SDL_FRect &buttonArea)
{
   const SDL_FRect focusArea = {buttonArea.x - kFocusWidth, buttonArea.y - kFocusWidth,
                                buttonArea.w + kFocusWidth * 2, buttonArea.h + kFocusWidth * 2};
   renderer.drawTexture(focusBackground.get(), focusArea, kHighlightColor);
}

void FilterPanel::drawGenerationButton(int generationId, const SDL_Rect &area)
{
   const std::string label =
      texts::kGeneration.in(settings.language()) + (" " + std::to_string(generationId));
   if (!selection.filter().hasGeneration(generationId)) {
      drawButton(label, area, kTrackColor, kTextColor);
      return;
   }

   const GenerationColors &colors = kGenerationColors[generationId - 1];
   const int halfWidth = area.w / 2;
   renderer.setClipArea({area.x, area.y, halfWidth, area.h});
   drawButton(label, area, colors.left, colors.leftText);
   renderer.setClipArea({area.x + halfWidth, area.y, halfWidth, area.h});
   drawButton(label, area, colors.right, colors.rightText);
   renderer.clearClipArea();
}

void FilterPanel::drawFormButton(api::FormGroup group, const SDL_Rect &area)
{
   const int groupIndex = static_cast<int>(group);
   const LabelColors &colors = kFormColors[groupIndex];
   const bool isMarked = selection.filter().hasForms(group);
   drawButton(texts::kFormFilters[groupIndex].in(settings.language()), area,
              isMarked ? colors.background : kTrackColor, isMarked ? colors.text : kTextColor);
}

void FilterPanel::drawButton(const std::string &label, const SDL_Rect &area, SDL_Color color,
                             SDL_Color textColor)
{
   const SDL_FRect drawnArea = toFloatArea(area);
   SDL_FRect labelArea = drawnArea;
   labelArea.x += kButtonPadding;
   labelArea.w -= kButtonPadding * 2;
   renderer.drawTexture(buttonBackground.get(), drawnArea, color);
   renderer.drawText(label, labelArea, gfx::FontSize::Medium, textColor,
                     gfx::TextAlignment::Center);
}

} // namespace ui
