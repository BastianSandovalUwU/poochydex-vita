#include "detail_screen.h"

#include "localization/texts.h"
#include "ui/pokedex_entries.h"
#include "ui/screen_bars.h"

namespace ui {

namespace {

constexpr SDL_FRect kSwipeArea = {0, kHeaderHeight, gfx::kScreenWidth, kFooterTop - kHeaderHeight};

// The next one first, because it is the most likely to be opened.
constexpr int kPreloadedNeighbors[] = {1, -1};

} // namespace

DetailScreen::DetailScreen(gfx::Renderer &targetRenderer, gfx::TextureLoader &imageLoader,
                           TouchButtons &screenButtons, const Settings &userSettings,
                           api::DetailLoader &pokemonDetailLoader,
                           api::EvolutionLoader &evolutionFamilyLoader,
                           PokemonSelection &pokemonSelection, audio::Speaker &appSpeaker)
   : textureLoader(imageLoader),
     touchButtons(screenButtons),
     settings(userSettings),
     detailLoader(pokemonDetailLoader),
     evolutionLoader(evolutionFamilyLoader),
     selection(pokemonSelection),
     view(targetRenderer, imageLoader, screenButtons, userSettings, pokemonDetailLoader),
     evolutionPanel(targetRenderer, imageLoader, screenButtons, userSettings,
                    evolutionFamilyLoader, pokemonSelection),
     formsPanel(targetRenderer, imageLoader, userSettings, pokemonSelection),
     gamesPanel(targetRenderer, screenButtons, userSettings, pokemonDetailLoader,
                pokemonSelection),
     cryButton(targetRenderer, screenButtons, userSettings),
     cryPlayer(appSpeaker)
{
}

void DetailScreen::open()
{
   shownPanel = Panel::None;
   showSelected();
   cryPlayer.playNext(requestedName);
}

void DetailScreen::close()
{
   cryPlayer.stop();
}

void DetailScreen::showSelected()
{
   cryPlayer.stop();
   requestDetails();
   openPanel(shownPanel == Panel::Forms && !hasForms() ? Panel::None : shownPanel);
}

void DetailScreen::openPanel(Panel panel)
{
   shownPanel = panel;
   if (panel == Panel::Evolutions) evolutionPanel.open();
   if (panel == Panel::Forms) formsPanel.open();
}

void DetailScreen::update(input::Gamepad &gamepad)
{
   using input::Action;
   handleTouch(gamepad);
   // In the evolutions and in the forms, the D-pad moves between them.
   const auto isAsked = [&](Action action, Action movement) {
      return gamepad.isPressedOrRepeated(action) ||
             (shownPanel == Panel::None && gamepad.isPressedOrRepeated(movement));
   };
   int distance = 0;
   if (isAsked(Action::PreviousPokemon, Action::MoveLeft)) --distance;
   if (isAsked(Action::NextPokemon, Action::MoveRight)) ++distance;
   if (distance != 0) selection.select(selection.index() + distance);
   updatePanel(gamepad);
   if (selection.selected().pokeApiName != requestedName) {
      showSelected();
      cryPlayer.playSoon(requestedName);
   }
   updateCry(gamepad);

   const api::PokemonSummary &pokemon = selection.selected();
   if (gamepad.isPressed(Action::NextPicture) && hasSeveralPictures(pokemon)) {
      choices.picture = nextPicture(pokemon, choices.picture);
   }
   if (gamepad.isPressed(Action::Retry)) retryFailures();
}

void DetailScreen::updatePanel(input::Gamepad &gamepad)
{
   using input::Action;
   if (gamepad.isPressed(Action::ToggleForms) && canToggleForms()) {
      openPanel(shownPanel == Panel::Forms ? Panel::None : Panel::Forms);
      return;
   }
   if (gamepad.isPressed(Action::Back)) {
      shownPanel = Panel::None;
      return;
   }
   switch (shownPanel) {
   case Panel::None:
      if (gamepad.isPressed(Action::Open)) {
         openPanel(Panel::Evolutions);
      } else if (gamepad.isPressed(Action::ChooseGame) && canChooseGame()) {
         openPanel(Panel::Games);
      }
      break;
   case Panel::Evolutions:
      evolutionPanel.update(gamepad);
      if (gamepad.isPressed(Action::Open)) selection.selectSpecies(evolutionPanel.focusedNumber());
      break;
   case Panel::Forms:
      formsPanel.update(gamepad);
      if (gamepad.isPressed(Action::Open)) selection.selectForm(formsPanel.focusedName());
      break;
   case Panel::Games:
      gamesPanel.update(gamepad, choices.game);
      if (gamepad.isPressed(Action::Open)) shownPanel = Panel::None;
      break;
   }
}

void DetailScreen::retryFailures()
{
   if (detailLoader.failure(requestedName)) detailLoader.retry();
   const bool hasEvolutions = shownPanel == Panel::Evolutions;
   if (hasEvolutions && evolutionLoader.failure(selection.selected().number)) {
      evolutionLoader.retry();
   }
}

bool DetailScreen::hasFailure() const
{
   const bool hasEvolutions = shownPanel == Panel::Evolutions;
   return detailLoader.failure(requestedName).has_value() ||
          (hasEvolutions && evolutionLoader.failure(selection.selected().number).has_value());
}

bool DetailScreen::hasForms() const
{
   return selection.formsOf(selection.selected().number).size() > 1;
}

// The same button tries again after a failure, except while the forms hide its message.
bool DetailScreen::canToggleForms() const
{
   return shownPanel == Panel::Forms || (hasForms() && !hasFailure());
}

bool DetailScreen::canChooseGame() const
{
   const api::PokemonDetail *detail = detailLoader.find(requestedName);
   return detail && findEntries(*detail, settings.language()).size() > 1;
}

void DetailScreen::handleTouch(input::Gamepad &gamepad)
{
   using input::Action;
   const input::TouchScreen &touchScreen = gamepad.touchScreen();
   if (touchScreen.isSwipedRight(kSwipeArea)) gamepad.press(Action::PreviousPokemon);
   if (touchScreen.isSwipedLeft(kSwipeArea)) gamepad.press(Action::NextPokemon);
   cryButton.update(gamepad);
   const bool isPictureTapped =
      touchScreen.isTapped(DetailView::kCardArea) && !cryButton.isTapped(gamepad);
   if (isPictureTapped) gamepad.press(Action::NextPicture);
   if (touchScreen.isTapped(DetailView::kEntryArea)) gamepad.press(Action::ChooseGame);
}

void DetailScreen::updateCry(const input::Gamepad &gamepad)
{
   if (gamepad.isPressed(input::Action::PlayCry)) {
      cryPlayer.playNext(selection.selected().pokeApiName);
   }
   cryPlayer.update();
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
      return pictureUrl(pokemon, availablePicture(pokemon, choices.picture));
   };
   if (!textureLoader.findLoaded(shownUrl(selection.selected()))) return;
   for (int distance : kPreloadedNeighbors) {
      const api::PokemonSummary *neighbor = selection.neighbor(distance);
      if (neighbor) textureLoader.find(shownUrl(*neighbor));
   }
}

std::vector<Control> DetailScreen::availableControls() const
{
   std::vector<Control> controls = {
      {texts::controls::kPrevious, input::Action::PreviousPokemon},
      {texts::controls::kNext, input::Action::NextPokemon},
   };
   // In the evolutions and in the forms, ✕ opens the one that has the focus: it has to be tapped
   // itself.
   if (shownPanel == Panel::Games) {
      controls.push_back({texts::controls::kChoose, input::Action::Open});
   } else if (hasOpenPanel()) {
      controls.push_back({texts::controls::kOpen, std::nullopt});
   } else {
      controls.push_back({texts::controls::kEvolutions, input::Action::Open});
   }
   if (canToggleForms()) {
      controls.push_back({texts::controls::kForms, input::Action::ToggleForms});
   }
   if (hasSeveralPictures(selection.selected())) {
      controls.push_back({texts::controls::kPicture, input::Action::NextPicture});
   }
   controls.push_back({texts::controls::kLanguage, input::Action::ToggleLanguage});
   controls.push_back({texts::controls::kBack, input::Action::Back});
   return controls;
}

void DetailScreen::draw()
{
   const api::PokemonSummary &pokemon = selection.selected();
   const std::string position = positionOf(selection);
   const std::vector<Control> controls = availableControls();
   if (hasOpenPanel()) {
      view.drawWithoutPanels(pokemon, position, choices.picture, controls);
   } else {
      view.draw(pokemon, position, choices, controls);
      if (canChooseGame()) {
         touchButtons.draw({{texts::controls::kChooseGame, input::Action::ChooseGame}},
                           settings.language(), DetailView::kEntryLabelArea,
                           gfx::TextAlignment::Right);
      }
   }
   cryButton.draw(cryPlayer, {texts::controls::kCry, input::Action::PlayCry});
   if (shownPanel == Panel::Evolutions) evolutionPanel.draw();
   if (shownPanel == Panel::Forms) formsPanel.draw();
   if (shownPanel == Panel::Games) gamesPanel.draw(choices.game);
   preloadNeighborPictures();
}

bool DetailScreen::hasOpenPanel() const
{
   return shownPanel != Panel::None;
}

const DetailChoices &DetailScreen::chosen() const
{
   return choices;
}

} // namespace ui
