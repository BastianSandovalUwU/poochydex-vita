#include "detail_screen.h"

#include "localization/texts.h"
#include "ui/screen_bars.h"

namespace ui {

namespace {

constexpr SDL_FRect kSwipeArea = {0, kHeaderHeight, gfx::kScreenWidth, kFooterTop - kHeaderHeight};

// In the evolutions, ✕ opens the one that has the focus: it has to be tapped itself.
std::vector<Control> availableControls(bool hasOpenEvolutions)
{
   const Control openControl = {texts::controls::kOpen, std::nullopt};
   const Control evolutionsControl = {texts::controls::kEvolutions, input::Action::Open};
   return {
      {texts::controls::kPrevious, input::Action::PreviousPokemon},
      {texts::controls::kNext, input::Action::NextPokemon},
      hasOpenEvolutions ? openControl : evolutionsControl,
      {texts::controls::kPicture, input::Action::NextPicture},
      {texts::controls::kLanguage, input::Action::ToggleLanguage},
      {texts::controls::kBack, input::Action::Back},
   };
}

// The next one first, because it is the most likely to be opened.
constexpr int kPreloadedNeighbors[] = {1, -1};

} // namespace

DetailScreen::DetailScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
                           TouchButtons &screenButtons, const Settings &userSettings,
                           api::DetailLoader &pokemonDetailLoader,
                           api::EvolutionLoader &evolutionFamilyLoader,
                           PokemonSelection &pokemonSelection)
   : textureLoader(imageLoader),
     detailLoader(pokemonDetailLoader),
     evolutionLoader(evolutionFamilyLoader),
     selection(pokemonSelection),
     view(targetRenderer, imageLoader, screenButtons, userSettings, pokemonDetailLoader),
     evolutionPanel(targetRenderer, imageLoader, screenButtons, userSettings,
                    evolutionFamilyLoader, pokemonSelection)
{
}

void DetailScreen::open()
{
   isEvolutionPanelOpen = false;
   showSelected();
}

void DetailScreen::showSelected()
{
   requestDetails();
   if (isEvolutionPanelOpen) evolutionPanel.open();
}

void DetailScreen::update(input::Gamepad &gamepad)
{
   using input::Action;
   handleTouch(gamepad);
   // In the evolutions, the D-pad moves between them.
   const auto isAsked = [&](Action action, Action movement) {
      return gamepad.isPressedOrRepeated(action) ||
             (!isEvolutionPanelOpen && gamepad.isPressedOrRepeated(movement));
   };
   int distance = 0;
   if (isAsked(Action::PreviousPokemon, Action::MoveLeft)) --distance;
   if (isAsked(Action::NextPokemon, Action::MoveRight)) ++distance;
   selection.select(selection.index() + distance);
   updateEvolutions(gamepad);
   if (selection.selected().pokeApiName != requestedName) showSelected();

   if (gamepad.isPressed(Action::NextPicture)) {
      pictureKind = nextPicture(selection.selected(), pictureKind);
   }
   const bool canRetry = detailLoader.failure(requestedName).has_value();
   if (canRetry && gamepad.isPressed(Action::Retry)) detailLoader.retry();
}

void DetailScreen::updateEvolutions(input::Gamepad &gamepad)
{
   using input::Action;
   if (!isEvolutionPanelOpen) {
      if (!gamepad.isPressed(Action::Open)) return;
      isEvolutionPanelOpen = true;
      evolutionPanel.open();
      return;
   }
   if (gamepad.isPressed(Action::Back)) {
      isEvolutionPanelOpen = false;
      return;
   }
   evolutionPanel.update(gamepad);
   if (gamepad.isPressed(Action::Open)) selection.selectSpecies(evolutionPanel.focusedNumber());
   const bool canRetry = evolutionLoader.failure(selection.selected().number).has_value();
   if (canRetry && gamepad.isPressed(Action::Retry)) evolutionLoader.retry();
}

void DetailScreen::handleTouch(input::Gamepad &gamepad)
{
   using input::Action;
   const input::TouchScreen &touchScreen = gamepad.touchScreen();
   if (touchScreen.isSwipedRight(kSwipeArea)) gamepad.press(Action::PreviousPokemon);
   if (touchScreen.isSwipedLeft(kSwipeArea)) gamepad.press(Action::NextPokemon);
   if (touchScreen.isTapped(DetailView::kCardArea)) gamepad.press(Action::NextPicture);
}

void DetailScreen::requestDetails()
{
   requestedName = selection.selected().pokeApiName;

   std::vector<std::string> pokeApiNames = {requestedName};
   for (int distance : kPreloadedNeighbors) {
      const api::PokemonSummary *neighbor = selection.neighbor(distance);
      if (neighbor) pokeApiNames.push_back(neighbor->pokeApiName);
   }
   detailLoader.request(std::move(pokeApiNames));
}

// They wait for the picture on screen, so that they do not slow down its download.
void DetailScreen::preloadNeighborPictures()
{
   const auto shownUrl = [this](const api::PokemonSummary &pokemon) {
      return pictureUrl(pokemon, availablePicture(pokemon, pictureKind));
   };
   if (!textureLoader.findLoaded(shownUrl(selection.selected()))) return;
   for (int distance : kPreloadedNeighbors) {
      const api::PokemonSummary *neighbor = selection.neighbor(distance);
      if (neighbor) textureLoader.find(shownUrl(*neighbor));
   }
}

void DetailScreen::draw()
{
   const std::vector<Control> controls = availableControls(isEvolutionPanelOpen);
   if (isEvolutionPanelOpen) {
      view.drawWithoutPanels(selection.selected(), positionOf(selection), pictureKind, controls);
      evolutionPanel.draw();
   } else {
      view.draw(selection.selected(), positionOf(selection), pictureKind, controls);
   }
   preloadNeighborPictures();
}

bool DetailScreen::hasOpenEvolutions() const
{
   return isEvolutionPanelOpen;
}

PictureKind DetailScreen::chosenPicture() const
{
   return pictureKind;
}

} // namespace ui
