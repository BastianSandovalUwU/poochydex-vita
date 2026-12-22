#include "names.h"

#include <cctype>

namespace localization {

namespace {

struct PokemonName {
   const char *identifier;
   const char *name;
};

// Their identifiers have the name of a form, or lack the punctuation of the official name.
constexpr PokemonName kOfficialNames[] = {
   {"nidoran-f", "Nidoran♀"},
   {"nidoran-m", "Nidoran♂"},
   {"farfetchd", "Farfetch’d"},
   {"mr-mime", "Mr. Mime"},
   {"ho-oh", "Ho-Oh"},
   {"deoxys-normal", "Deoxys"},
   {"wormadam-plant", "Wormadam"},
   {"mime-jr", "Mime Jr."},
   {"porygon-z", "Porygon-Z"},
   {"giratina-altered", "Giratina"},
   {"shaymin-land", "Shaymin"},
   {"basculin-red-striped", "Basculin"},
   {"darmanitan-standard", "Darmanitan"},
   {"tornadus-incarnate", "Tornadus"},
   {"thundurus-incarnate", "Thundurus"},
   {"landorus-incarnate", "Landorus"},
   {"keldeo-ordinary", "Keldeo"},
   {"meloetta-aria", "Meloetta"},
   {"flabebe", "Flabébé"},
   {"meowstic-male", "Meowstic"},
   {"aegislash-shield", "Aegislash"},
   {"pumpkaboo-average", "Pumpkaboo"},
   {"gourgeist-average", "Gourgeist"},
   {"zygarde-50", "Zygarde"},
   {"oricorio-baile", "Oricorio"},
   {"lycanroc-midday", "Lycanroc"},
   {"wishiwashi-solo", "Wishiwashi"},
   {"type-null", "Type: Null"},
   {"minior-red-meteor", "Minior"},
   {"mimikyu-disguised", "Mimikyu"},
   {"jangmo-o", "Jangmo-o"},
   {"hakamo-o", "Hakamo-o"},
   {"kommo-o", "Kommo-o"},
   {"toxtricity-amped", "Toxtricity"},
   {"sirfetchd", "Sirfetch’d"},
   {"mr-rime", "Mr. Rime"},
   {"eiscue-ice", "Eiscue"},
   {"indeedee-male", "Indeedee"},
   {"morpeko-full-belly", "Morpeko"},
   {"urshifu-single-strike", "Urshifu"},
   {"basculegion-male", "Basculegion"},
   {"enamorus-incarnate", "Enamorus"},
   {"oinkologne-male", "Oinkologne"},
   {"maushold-family-of-four", "Maushold"},
   {"squawkabilly-green-plumage", "Squawkabilly"},
   {"palafin-zero", "Palafin"},
   {"tatsugiri-curly", "Tatsugiri"},
   {"dudunsparce-two-segment", "Dudunsparce"},
   {"wo-chien", "Wo-Chien"},
   {"chien-pao", "Chien-Pao"},
   {"ting-lu", "Ting-Lu"},
   {"chi-yu", "Chi-Yu"},
};

// All the other Pokemon have the same name in both languages.
constexpr PokemonName kSpanishNames[] = {
   {"type-null", "Código Cero"},
   {"great-tusk", "Colmilargo"},
   {"scream-tail", "Colagrito"},
   {"brute-bonnet", "Furioseta"},
   {"flutter-mane", "Melenaleteo"},
   {"slither-wing", "Reptalada"},
   {"sandy-shocks", "Pelarena"},
   {"iron-treads", "Ferrodada"},
   {"iron-bundle", "Ferrosaco"},
   {"iron-hands", "Ferropalmas"},
   {"iron-jugulis", "Ferrocuello"},
   {"iron-moth", "Ferropolilla"},
   {"iron-thorns", "Ferropúas"},
   {"roaring-moon", "Bramaluna"},
   {"iron-valiant", "Ferropaladín"},
   {"walking-wake", "Ondulagua"},
   {"iron-leaves", "Ferroverdor"},
   {"gouging-fire", "Flamariete"},
   {"raging-bolt", "Electrofuria"},
   {"iron-boulder", "Ferromole"},
   {"iron-crown", "Ferrotesta"},
};

// What the forms add to the name of their species.
struct FormNamePattern {
   const char *identifierPart;
   Text textBefore;
   Text textAfter;
};

constexpr FormNamePattern kFormNamePatterns[] = {
   {"-alola", {"Alolan ", ""}, {"", " de Alola"}},
   {"-galar", {"Galarian ", ""}, {"", " de Galar"}},
   {"-paldea", {"Paldean ", ""}, {"", " de Paldea"}},
   {"-hisui", {"Hisuian ", ""}, {"", " de Hisui"}},
   {"-gmax", {"Gigantamax ", ""}, {"", " Gigamax"}},
   {"-mega", {"Mega ", "Mega-"}, {"", ""}},
};

struct SpecialFormName {
   const char *identifier;
   Text name;
};

// The species that have several forms of the same kind.
constexpr SpecialFormName kSpecialFormNames[] = {
   {"tauros-paldea-combat-breed",
    {"Paldean Tauros (Combat Breed)", "Tauros de Paldea (Variedad Combatiente)"}},
   {"tauros-paldea-blaze-breed",
    {"Paldean Tauros (Blaze Breed)", "Tauros de Paldea (Variedad Ardiente)"}},
   {"tauros-paldea-aqua-breed",
    {"Paldean Tauros (Aqua Breed)", "Tauros de Paldea (Variedad Acuática)"}},
   {"toxtricity-amped-gmax", {"Gigantamax Amped Toxtricity", "Toxtricity Forma Aguda Gigamax"}},
   {"toxtricity-low-key-gmax",
    {"Gigantamax Low Key Toxtricity", "Toxtricity Forma Grave Gigamax"}},
   {"urshifu-single-strike-gmax",
    {"Gigantamax Single Strike Urshifu", "Urshifu Estilo Brusco Gigamax"}},
   {"urshifu-rapid-strike-gmax",
    {"Gigantamax Rapid Strike Urshifu", "Urshifu Estilo Fluido Gigamax"}},
};

struct IdentifiedName {
   const char *identifier;
   Text name;
};

// The games that have the most recent Pokedex entry of some Pokemon.
constexpr IdentifiedName kGameNames[] = {
   {"ultra-moon", {"Ultra Moon", "Ultraluna"}},
   {"alpha-sapphire", {"Alpha Sapphire", "Zafiro Alfa"}},
   {"shield", {"Shield", "Escudo"}},
   {"shining-pearl", {"Shining Pearl", "Perla Reluciente"}},
   {"legends-arceus", {"Legends: Arceus", "Leyendas: Arceus"}},
   {"violet", {"Violet", "Púrpura"}},
   {"legends-za", {"Legends: Z-A", "Leyendas: Z-A"}},
};

constexpr IdentifiedName kItemNames[] = {
   {"auspicious-armor", {"Auspicious Armor", "Armadura Auspiciosa"}},
   {"berry-sweet", {"Berry Sweet", "Confite Fruto"}},
   {"black-augurite", {"Black Augurite", "Mineral Negro"}},
   {"chipped-pot", {"Chipped Pot", "Tetera Rota"}},
   {"clover-sweet", {"Clover Sweet", "Confite Trébol"}},
   {"cracked-pot", {"Cracked Pot", "Tetera Agrietada"}},
   {"dawn-stone", {"Dawn Stone", "Piedra Alba"}},
   {"deep-sea-scale", {"Deep Sea Scale", "Escama Marina"}},
   {"deep-sea-tooth", {"Deep Sea Tooth", "Diente Marino"}},
   {"dragon-scale", {"Dragon Scale", "Escama Dragón"}},
   {"dubious-disc", {"Dubious Disc", "Disco Extraño"}},
   {"dusk-stone", {"Dusk Stone", "Piedra Noche"}},
   {"electirizer", {"Electirizer", "Electrizador"}},
   {"fire-stone", {"Fire Stone", "Piedra Fuego"}},
   {"flower-sweet", {"Flower Sweet", "Confite Flor"}},
   {"galarica-cuff", {"Galarica Cuff", "Brazal Galanuez"}},
   {"galarica-wreath", {"Galarica Wreath", "Corona Galanuez"}},
   {"ice-stone", {"Ice Stone", "Piedra Hielo"}},
   {"kings-rock", {"King’s Rock", "Roca del Rey"}},
   {"leaf-stone", {"Leaf Stone", "Piedra Hoja"}},
   {"love-sweet", {"Love Sweet", "Confite Corazón"}},
   {"magmarizer", {"Magmarizer", "Magmatizador"}},
   {"malicious-armor", {"Malicious Armor", "Armadura Maldita"}},
   {"masterpiece-teacup", {"Masterpiece Teacup", "Cuenco Exquisito"}},
   {"metal-alloy", {"Metal Alloy", "Metal Compuesto"}},
   {"metal-coat", {"Metal Coat", "Revest. Metálico"}},
   {"moon-stone", {"Moon Stone", "Piedra Lunar"}},
   {"oval-stone", {"Oval Stone", "Piedra Oval"}},
   {"peat-block", {"Peat Block", "Bloque de Turba"}},
   {"prism-scale", {"Prism Scale", "Escama Bella"}},
   {"protector", {"Protector", "Protector"}},
   {"razor-claw", {"Razor Claw", "Garra Afilada"}},
   {"razor-fang", {"Razor Fang", "Colmillo Agudo"}},
   {"reaper-cloth", {"Reaper Cloth", "Tela Terrible"}},
   {"ribbon-sweet", {"Ribbon Sweet", "Confite Lazo"}},
   {"sachet", {"Sachet", "Saquito Fragante"}},
   {"scroll-of-darkness", {"Scroll of Darkness", "Manuscrito Sombras"}},
   {"scroll-of-waters", {"Scroll of Waters", "Manuscrito Aguas"}},
   {"shiny-stone", {"Shiny Stone", "Piedra Día"}},
   {"star-sweet", {"Star Sweet", "Confite Estrella"}},
   {"strawberry-sweet", {"Strawberry Sweet", "Confite Fresa"}},
   {"sun-stone", {"Sun Stone", "Piedra Solar"}},
   {"sweet-apple", {"Sweet Apple", "Manzana Dulce"}},
   {"syrupy-apple", {"Syrupy Apple", "Manzana Melosa"}},
   {"tart-apple", {"Tart Apple", "Manzana Ácida"}},
   {"thunder-stone", {"Thunder Stone", "Piedra Trueno"}},
   {"unremarkable-teacup", {"Unremarkable Teacup", "Cuenco Mediocre"}},
   {"up-grade", {"Upgrade", "Mejora"}},
   {"water-stone", {"Water Stone", "Piedra Agua"}},
   {"whipped-dream", {"Whipped Dream", "Dulce de Nata"}},
};

constexpr IdentifiedName kMoveNames[] = {
   {"ancient-power", {"Ancient Power", "Poder Pasado"}},
   {"barb-barrage", {"Barb Barrage", "Mil Púas Tóxicas"}},
   {"double-hit", {"Double Hit", "Doble Golpe"}},
   {"dragon-cheer", {"Dragon Cheer", "Bramido Dragón"}},
   {"dragon-pulse", {"Dragon Pulse", "Pulso Dragón"}},
   {"hyper-drill", {"Hyper Drill", "Hipertaladro"}},
   {"mimic", {"Mimic", "Mimético"}},
   {"psyshield-bash", {"Psyshield Bash", "Asalto Barrera"}},
   {"rage-fist", {"Rage Fist", "Puño Furia"}},
   {"rollout", {"Rollout", "Rodar"}},
   {"stomp", {"Stomp", "Pisotón"}},
   {"taunt", {"Taunt", "Mofa"}},
   {"twin-beam", {"Twin Beam", "Láser Doble"}},
};

constexpr Text kTypeNames[] = {
   {"Normal", "Normal"},      {"Fighting", "Lucha"},   {"Flying", "Volador"},
   {"Poison", "Veneno"},      {"Ground", "Tierra"},    {"Rock", "Roca"},
   {"Bug", "Bicho"},          {"Ghost", "Fantasma"},   {"Steel", "Acero"},
   {"Fire", "Fuego"},         {"Water", "Agua"},       {"Grass", "Planta"},
   {"Electric", "Eléctrico"}, {"Psychic", "Psíquico"}, {"Ice", "Hielo"},
   {"Dragon", "Dragón"},      {"Dark", "Siniestro"},   {"Fairy", "Hada"},
};

// Returns nullptr when the Pokemon is not in the table.
template <size_t kNameCount>
const char *findName(const PokemonName (&names)[kNameCount], const std::string &identifier)
{
   for (const PokemonName &entry : names) {
      if (identifier == entry.identifier) return entry.name;
   }
   return nullptr;
}

// "shining-pearl" -> "Shining Pearl"
std::string capitalizeWords(std::string identifier)
{
   bool startsWord = true;
   for (char &character : identifier) {
      if (character == '-') {
         character = ' ';
      } else if (startsWord) {
         character = (char)std::toupper((unsigned char)character);
      }
      startsWord = character == ' ';
   }
   return identifier;
}

// The ones that are not in the table are shown in English.
template <size_t kNameCount>
std::string findName(const IdentifiedName (&names)[kNameCount], const std::string &identifier,
                     Language language)
{
   for (const IdentifiedName &entry : names) {
      if (identifier == entry.identifier) return entry.name.in(language);
   }
   return capitalizeWords(identifier);
}

// "charizard-mega-x" -> " X", for the species with several Mega Evolutions.
std::string finalLetter(const std::string &identifier)
{
   const size_t lastDash = identifier.rfind('-');
   const bool endsWithLetter = lastDash != std::string::npos && lastDash + 2 == identifier.size();
   return endsWithLetter ? capitalizeWords(identifier.substr(lastDash)) : "";
}

} // namespace

LocalizedText pokemonName(const std::string &identifier)
{
   const char *officialName = findName(kOfficialNames, identifier);
   const std::string englishName = officialName ? officialName : capitalizeWords(identifier);
   const char *spanishName = findName(kSpanishNames, identifier);
   return {englishName, spanishName ? spanishName : englishName};
}

FormName formName(const std::string &identifier, const LocalizedText &speciesName)
{
   const std::string letter = finalLetter(identifier);
   const LocalizedText shortName = {speciesName.english + letter, speciesName.spanish + letter};
   for (const SpecialFormName &entry : kSpecialFormNames) {
      if (identifier == entry.identifier) {
         return {shortName, {entry.name.english, entry.name.spanish}};
      }
   }
   for (const FormNamePattern &pattern : kFormNamePatterns) {
      if (identifier.find(pattern.identifierPart) == std::string::npos) continue;
      return {shortName,
              {pattern.textBefore.english + shortName.english + pattern.textAfter.english,
               pattern.textBefore.spanish + shortName.spanish + pattern.textAfter.spanish}};
   }
   return {shortName, shortName};
}

std::string gameName(const std::string &identifier, Language language)
{
   return findName(kGameNames, identifier, language);
}

std::string itemName(const std::string &identifier, Language language)
{
   return findName(kItemNames, identifier, language);
}

std::string moveName(const std::string &identifier, Language language)
{
   return findName(kMoveNames, identifier, language);
}

std::string typeName(const std::string &type, Language language)
{
   for (const Text &name : kTypeNames) {
      if (type == name.english) return name.in(language);
   }
   return type;
}

} // namespace localization
