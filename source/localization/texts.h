#pragma once

#include "localization/language.h"

// Everything the app writes on the screen, in both languages. The words are the ones of the web
// app. The names of Pokemon, types and games are in names.cpp, and the rest of the data comes
// translated from PokeAPI.
namespace texts {

using localization::Text;

// What each button does. The one of the language says what it changes to.
namespace controls {

constexpr Text kOpen = {"✕: Open", "✕: Abrir"};
constexpr Text kEvolutions = {"✕: Evolutions", "✕: Evoluciones"};
constexpr Text kFilters = {"△: Filters", "△: Filtros"};
constexpr Text kPage = {"L / R: Page", "L / R: Página"};
constexpr Text kMarkFilter = {"✕: Select", "✕: Marcar"};
constexpr Text kClearFilters = {"□: Clear filters", "□: Quitar filtros"};
constexpr Text kClose = {"○: Close", "○: Cerrar"};
constexpr Text kPrevious = {"L: Previous", "L: Anterior"};
constexpr Text kNext = {"R: Next", "R: Siguiente"};
constexpr Text kPicture = {"△: Image", "△: Imagen"};
constexpr Text kForms = {"□: Forms", "□: Formas"};
// Next to a speaker, without room for more.
constexpr Text kCry = {"SELECT", "SELECT"};
constexpr Text kChooseGame = {"↓: Choose game", "↓: Elegir juego"};
constexpr Text kChoose = {"✕: Choose", "✕: Elegir"};
constexpr Text kBack = {"○: Back", "○: Volver"};
constexpr Text kPlayMusic = {"□: Play music", "□: Poner música"};
constexpr Text kStopMusic = {"□: Stop music", "□: Quitar música"};
// While the button tries again after a failure, the music only has the touchscreen.
constexpr Text kPlayMusicByTouch = {"Play music", "Poner música"};
constexpr Text kStopMusicByTouch = {"Stop music", "Quitar música"};
constexpr Text kLanguage = {"START: Español", "START: English"};

} // namespace controls

constexpr Text kListTitle = {"Pokémon List", "Listado de Pokémon"};
constexpr Text kLoadingList = {"Loading...", "Cargando..."};
constexpr Text kUpdatingList = {"Updating...", "Actualizando..."};
constexpr Text kSavedList = {"Showing the saved list - Press □ to update",
                             "Mostrando la lista guardada - Pulsa □ para actualizar"};
constexpr Text kNoMatches = {"No Pokémon found that match the applied filters.",
                             "No hay Pokémon que coincidan con los filtros aplicados."};

constexpr Text kFilterTitle = {"Search Filters", "Filtros de búsqueda"};
constexpr Text kPokemon = {"Pokémon", "Pokémon"};
constexpr Text kGeneration = {"Generation", "Generación"};
constexpr Text kFormsNotLoaded = {"The forms could not be loaded",
                                  "No se pudieron cargar las formas"};

// In the order of api::FormGroup.
constexpr Text kFormFilters[] = {
   {"Alola Forms", "Formas Alola"},          {"Galar Forms", "Formas Galar"},
   {"Paldea Forms", "Formas Paldea"},        {"Hisui Forms", "Formas Hisui"},
   {"Gigantamax Forms", "Formas Gigamax"},   {"Mega Forms", "Formas Mega"}};
constexpr Text kFormLabels[] = {{"Alola", "Alola"},   {"Galar", "Galar"},
                                {"Paldea", "Paldea"}, {"Hisui", "Hisui"},
                                {"Gigantamax", "Gigamax"}, {"Mega", "Mega"}};

// What the detail says about a picture that is not the usual one.
struct PictureTexts {
   Text name;
   Text loading;
   Text notAvailable;
};
constexpr PictureTexts kShiny = {{"Shiny", "Shiny"},
                                 {"Loading shiny...", "Cargando shiny..."},
                                 {"Shiny not available", "Shiny no disponible"}};
constexpr PictureTexts kSugimori = {{"Sugimori", "Sugimori"},
                                    {"Loading Sugimori...", "Cargando Sugimori..."},
                                    {"Sugimori not available", "Sugimori no disponible"}};
constexpr PictureTexts kGlobalLink = {{"Global Link", "Global Link"},
                                      {"Loading Global Link...", "Cargando Global Link..."},
                                      {"Global Link not available", "Global Link no disponible"}};

// The cries of a Pokemon, and why one does not play. They go below a small button.
constexpr Text kCurrentCry = {"Current", "Actual"};
constexpr Text kOldCry = {"Previous", "Antiguo"};
constexpr Text kCryOffline = {"Offline", "Sin red"};
constexpr Text kCryFailed = {"Error", "Error"};

constexpr Text kHeight = {"Height", "Altura"};
constexpr Text kWeight = {"Weight", "Peso"};
constexpr Text kAbility = {"Ability", "Habilidad"};
constexpr Text kHiddenAbility = {"Hidden ability", "Habilidad oculta"};
constexpr Text kPokedexEntry = {"Pokédex entry", "Descripción Pokédex"};

constexpr Text kChooseGame = {"Choose the game of the Pokédex entry",
                              "Elige el juego de la descripción Pokédex"};

constexpr Text kStatNames[] = {{"HP", "PS"},            {"Attack", "Ataque"},
                               {"Defense", "Defensa"},  {"Sp. Atk", "At. esp"},
                               {"Sp. Def", "Def. esp"}, {"Speed", "Velocidad"}};
constexpr Text kStatTotal = {"Total", "Total"};

constexpr Text kForms = {"Forms", "Formas"};
constexpr Text kEvolutionChain = {"Evolution chain", "Cadena evolutiva"};
constexpr Text kNoEvolutions = {"This Pokémon does not evolve", "Este Pokémon no evoluciona"};

// How a Pokemon evolves. Each "{}" is replaced with a value.
namespace evolution {

constexpr Text kLevel = {"Level {}", "Nivel {}"};
constexpr Text kLevelUp = {"Level up", "Subir de nivel"};
constexpr Text kFriendship = {"Friendship", "Amistad"};
constexpr Text kSteps = {"Level up after {} steps", "Subir de nivel tras {} pasos"};
constexpr Text kTrade = {"Trade", "Intercambio"};
constexpr Text kTradeFor = {"Trade for {}", "Intercambio por {}"};
constexpr Text kUseMove = {"Use {} {} times", "Usar {} {} veces"};
constexpr Text kSpin = {"Spin while holding a Sweet", "Girar llevando un confite"};
constexpr Text kShed = {"Appears with Ninjask, with room in the party",
                        "Aparece con Ninjask, si hay hueco en el equipo"};
constexpr Text kCriticalHits = {"3 critical hits in one battle",
                                "3 golpes críticos en un combate"};
constexpr Text kTakeDamage = {"Lose {} HP and go under the stone arch in the Wild Area",
                              "Perder {} PS y pasar bajo el arco de piedra del Área Silvestre"};
constexpr Text kRecoil = {"Lose {} HP from recoil", "Perder {} PS por retroceso"};
constexpr Text kDefeatedBisharp = {"Defeat 3 Bisharp with a Leader’s Crest",
                                   "Derrotar a 3 Bisharp con Distintivo de Líder"};
constexpr Text kGimmighoulCoins = {"Level up with 999 Gimmighoul Coins",
                                   "Subir de nivel con 999 Monedas de Gimmighoul"};
constexpr Text kMeltanCandies = {"400 Meltan Candies in Pokémon GO",
                                 "400 Caramelos Meltan en Pokémon GO"};
constexpr Text kSpecial = {"Special method", "Método especial"};

constexpr Text kItemSeparator = {" or ", " o "};
constexpr Text kHolding = {"holding {}", "llevando {}"};
constexpr Text kKnowingMove = {"knowing {}", "sabiendo {}"};
constexpr Text kKnowingMoveType = {"knowing a {}-type move", "sabiendo un movimiento {}"};
constexpr Text kWithSpecies = {"with {} in the party", "con {} en el equipo"};
constexpr Text kWithType = {"with a {} type in the party", "con un tipo {} en el equipo"};
constexpr Text kDay = {"by day", "de día"};
constexpr Text kNight = {"by night", "de noche"};
constexpr Text kDusk = {"at dusk", "al atardecer"};
constexpr Text kFullMoon = {"with a full moon", "con luna llena"};
constexpr Text kFemale = {"female", "hembra"};
constexpr Text kMale = {"male", "macho"};
constexpr Text kHigherAttack = {"Attack above Defense", "Ataque mayor que Defensa"};
constexpr Text kLowerAttack = {"Attack below Defense", "Ataque menor que Defensa"};
constexpr Text kEqualAttack = {"Attack equal to Defense", "Ataque igual a Defensa"};
constexpr Text kRain = {"while it rains", "con lluvia"};
constexpr Text kUpsideDown = {"with the console upside down", "con la consola al revés"};
constexpr Text kMultiplayer = {"in multiplayer", "en multijugador"};
constexpr Text kInBattle = {"in battle", "en combate"};
constexpr Text kRandom = {"at random", "al azar"};
constexpr Text kForm = {"{} form", "forma de {}"};
constexpr Text kWhiteStripedForm = {"White-Striped Form", "forma Raya Blanca"};

} // namespace evolution

constexpr Text kNoConnection = {"No internet connection", "Sin conexión a internet"};
constexpr Text kRequestFailed = {"The download failed", "La descarga falló"};
constexpr Text kUnexpectedResponse = {"The server sent an unexpected response",
                                      "El servidor envió una respuesta inesperada"};
constexpr Text kRetry = {"Press □ to try again", "Pulsa □ para reintentar"};

} // namespace texts
