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
   {"darmanitan-galar-zen",
    {"Galarian Darmanitan (Zen Mode)", "Darmanitan de Galar (Modo Daruma)"}},
   {"meowstic-male-mega", {"Mega Meowstic (Male)", "Mega-Meowstic (Macho)"}},
   {"meowstic-female-mega", {"Mega Meowstic (Female)", "Mega-Meowstic (Hembra)"}},
   {"magearna-original-mega",
    {"Mega Magearna (Original Color)", "Mega-Magearna (Color Vetusto)"}},
   {"tatsugiri-curly-mega", {"Mega Tatsugiri (Curly Form)", "Mega-Tatsugiri (Forma Curvada)"}},
   {"tatsugiri-droopy-mega",
    {"Mega Tatsugiri (Droopy Form)", "Mega-Tatsugiri (Forma Lánguida)"}},
   {"tatsugiri-stretchy-mega",
    {"Mega Tatsugiri (Stretchy Form)", "Mega-Tatsugiri (Forma Recta)"}},
};

// The forms that belong to no filter of the list. Most of the names do not say the species.
constexpr SpecialFormName kOtherFormNames[] = {
   {"pikachu-original-cap", {"Original Cap", "Gorra Original"}},
   {"pikachu-hoenn-cap", {"Hoenn Cap", "Gorra Hoenn"}},
   {"pikachu-sinnoh-cap", {"Sinnoh Cap", "Gorra Sinnoh"}},
   {"pikachu-unova-cap", {"Unova Cap", "Gorra Teselia"}},
   {"pikachu-kalos-cap", {"Kalos Cap", "Gorra Kalos"}},
   {"pikachu-alola-cap", {"Alola Cap", "Gorra Alola"}},
   {"pikachu-partner-cap", {"Partner Cap", "Gorra Compañero"}},
   {"pikachu-world-cap", {"World Cap", "Gorra Trotamundos"}},
   {"castform-sunny", {"Sunny Form", "Forma Sol"}},
   {"castform-rainy", {"Rainy Form", "Forma Lluvia"}},
   {"castform-snowy", {"Snowy Form", "Forma Nieve"}},
   {"kyogre-primal", {"Primal Kyogre", "Kyogre Primigenio"}},
   {"groudon-primal", {"Primal Groudon", "Groudon Primigenio"}},
   {"deoxys-attack", {"Attack Forme", "Forma Ataque"}},
   {"deoxys-defense", {"Defense Forme", "Forma Defensa"}},
   {"deoxys-speed", {"Speed Forme", "Forma Velocidad"}},
   {"wormadam-sandy", {"Sandy Cloak", "Tronco Arena"}},
   {"wormadam-trash", {"Trash Cloak", "Tronco Basura"}},
   {"rotom-heat", {"Heat Rotom", "Rotom Calor"}},
   {"rotom-wash", {"Wash Rotom", "Rotom Lavado"}},
   {"rotom-frost", {"Frost Rotom", "Rotom Frío"}},
   {"rotom-fan", {"Fan Rotom", "Rotom Ventilador"}},
   {"rotom-mow", {"Mow Rotom", "Rotom Corte"}},
   {"dialga-origin", {"Origin Forme", "Forma Origen"}},
   {"palkia-origin", {"Origin Forme", "Forma Origen"}},
   {"giratina-origin", {"Origin Forme", "Forma Origen"}},
   {"shaymin-sky", {"Sky Forme", "Forma Cielo"}},
   {"basculin-blue-striped", {"Blue-Striped Form", "Forma Raya Azul"}},
   {"basculin-white-striped", {"White-Striped Form", "Forma Raya Blanca"}},
   {"darmanitan-zen", {"Zen Mode", "Modo Daruma"}},
   {"tornadus-therian", {"Therian Forme", "Forma Tótem"}},
   {"thundurus-therian", {"Therian Forme", "Forma Tótem"}},
   {"landorus-therian", {"Therian Forme", "Forma Tótem"}},
   {"kyurem-black", {"Black Kyurem", "Kyurem Negro"}},
   {"kyurem-white", {"White Kyurem", "Kyurem Blanco"}},
   {"keldeo-resolute", {"Resolute Form", "Forma Brío"}},
   {"meloetta-pirouette", {"Pirouette Forme", "Forma Danza"}},
   {"greninja-ash", {"Ash-Greninja", "Forma Ash"}},
   {"floette-eternal", {"Eternal Flower", "Flor Eterna"}},
   {"meowstic-female", {"Female", "Hembra"}},
   {"aegislash-blade", {"Blade Forme", "Forma Filo"}},
   {"pumpkaboo-small", {"Small Size", "Tamaño Pequeño"}},
   {"pumpkaboo-large", {"Large Size", "Tamaño Grande"}},
   {"pumpkaboo-super", {"Super Size", "Tamaño Extragrande"}},
   {"gourgeist-small", {"Small Size", "Tamaño Pequeño"}},
   {"gourgeist-large", {"Large Size", "Tamaño Grande"}},
   {"gourgeist-super", {"Super Size", "Tamaño Extragrande"}},
   {"zygarde-complete", {"Complete Forme", "Forma Completa"}},
   {"zygarde-10", {"10% Forme", "Forma 10 %"}},
   {"hoopa-unbound", {"Hoopa Unbound", "Hoopa Desatado"}},
   {"oricorio-pom-pom", {"Pom-Pom Style", "Estilo Animado"}},
   {"oricorio-pau", {"Pa’u Style", "Estilo Plácido"}},
   {"oricorio-sensu", {"Sensu Style", "Estilo Refinado"}},
   {"lycanroc-midnight", {"Midnight Form", "Forma Nocturna"}},
   {"lycanroc-dusk", {"Dusk Form", "Forma Crepuscular"}},
   {"wishiwashi-school", {"School Form", "Forma Banco"}},
   {"minior-red", {"Red Core", "Núcleo Rojo"}},
   {"minior-orange", {"Orange Core", "Núcleo Naranja"}},
   {"minior-yellow", {"Yellow Core", "Núcleo Amarillo"}},
   {"minior-green", {"Green Core", "Núcleo Verde"}},
   {"minior-blue", {"Blue Core", "Núcleo Azul"}},
   {"minior-indigo", {"Indigo Core", "Núcleo Añil"}},
   {"minior-violet", {"Violet Core", "Núcleo Violeta"}},
   {"mimikyu-busted", {"Busted Form", "Forma Descubierta"}},
   {"necrozma-dusk", {"Dusk Mane", "Melena Crepuscular"}},
   {"necrozma-dawn", {"Dawn Wings", "Alas del Alba"}},
   {"necrozma-ultra", {"Ultra Necrozma", "Ultra-Necrozma"}},
   {"magearna-original", {"Original Color", "Color Vetusto"}},
   {"cramorant-gulping", {"Gulping Form", "Forma Tragatodo"}},
   {"cramorant-gorging", {"Gorging Form", "Forma Engulletodo"}},
   {"toxtricity-low-key", {"Low Key Form", "Forma Grave"}},
   {"eiscue-noice", {"Noice Face", "Cara Deshielo"}},
   {"indeedee-female", {"Female", "Hembra"}},
   {"morpeko-hangry", {"Hangry Mode", "Forma Voraz"}},
   {"zacian-crowned", {"Crowned Sword", "Espada Suprema"}},
   {"zamazenta-crowned", {"Crowned Shield", "Escudo Supremo"}},
   {"eternatus-eternamax", {"Eternamax", "Dinamax Infinito"}},
   {"urshifu-rapid-strike", {"Rapid Strike Style", "Estilo Fluido"}},
   {"zarude-dada", {"Dada", "Papá"}},
   {"calyrex-ice", {"Ice Rider", "Jinete Glacial"}},
   {"calyrex-shadow", {"Shadow Rider", "Jinete Espectral"}},
   {"ursaluna-bloodmoon", {"Bloodmoon", "Luna Carmesí"}},
   {"basculegion-female", {"Female", "Hembra"}},
   {"enamorus-therian", {"Therian Forme", "Forma Tótem"}},
   {"oinkologne-female", {"Female", "Hembra"}},
   {"maushold-family-of-three", {"Family of Three", "Familia de Tres"}},
   {"squawkabilly-blue-plumage", {"Blue Plumage", "Plumaje Azul"}},
   {"squawkabilly-yellow-plumage", {"Yellow Plumage", "Plumaje Amarillo"}},
   {"squawkabilly-white-plumage", {"White Plumage", "Plumaje Blanco"}},
   {"palafin-hero", {"Hero Form", "Forma Heroica"}},
   {"tatsugiri-droopy", {"Droopy Form", "Forma Lánguida"}},
   {"tatsugiri-stretchy", {"Stretchy Form", "Forma Recta"}},
   {"dudunsparce-three-segment", {"Three-Segment Form", "Forma Trinodular"}},
   {"gimmighoul-roaming", {"Roaming Form", "Forma Andante"}},
   {"ogerpon-wellspring-mask", {"Wellspring Mask", "Máscara Fuente"}},
   {"ogerpon-hearthflame-mask", {"Hearthflame Mask", "Máscara Horno"}},
   {"ogerpon-cornerstone-mask", {"Cornerstone Mask", "Máscara Cimiento"}},
   {"terapagos-terastal", {"Terastal Form", "Forma Teracristal"}},
   {"terapagos-stellar", {"Stellar Form", "Forma Astral"}},
};

struct IdentifiedName {
   const char *identifier;
   Text name;
};

// The games that have the most recent Pokedex entry of some Pokemon.
constexpr IdentifiedName kGameNames[] = {
   {"red", {"Red", "Rojo"}},
   {"blue", {"Blue", "Azul"}},
   {"yellow", {"Yellow", "Amarillo"}},
   {"gold", {"Gold", "Oro"}},
   {"silver", {"Silver", "Plata"}},
   {"crystal", {"Crystal", "Cristal"}},
   {"ruby", {"Ruby", "Rubí"}},
   {"sapphire", {"Sapphire", "Zafiro"}},
   {"emerald", {"Emerald", "Esmeralda"}},
   {"firered", {"FireRed", "Rojo Fuego"}},
   {"leafgreen", {"LeafGreen", "Verde Hoja"}},
   {"diamond", {"Diamond", "Diamante"}},
   {"pearl", {"Pearl", "Perla"}},
   {"platinum", {"Platinum", "Platino"}},
   {"heartgold", {"HeartGold", "Oro HeartGold"}},
   {"soulsilver", {"SoulSilver", "Plata SoulSilver"}},
   {"black", {"Black", "Negro"}},
   {"white", {"White", "Blanco"}},
   {"black-2", {"Black 2", "Negro 2"}},
   {"white-2", {"White 2", "Blanco 2"}},
   {"x", {"X", "X"}},
   {"y", {"Y", "Y"}},
   {"omega-ruby", {"Omega Ruby", "Rubí Omega"}},
   {"alpha-sapphire", {"Alpha Sapphire", "Zafiro Alfa"}},
   {"sun", {"Sun", "Sol"}},
   {"moon", {"Moon", "Luna"}},
   {"ultra-sun", {"Ultra Sun", "Ultrasol"}},
   {"ultra-moon", {"Ultra Moon", "Ultraluna"}},
   {"lets-go-pikachu", {"Let’s Go, Pikachu!", "Let’s Go, Pikachu!"}},
   {"lets-go-eevee", {"Let’s Go, Eevee!", "Let’s Go, Eevee!"}},
   {"sword", {"Sword", "Espada"}},
   {"shield", {"Shield", "Escudo"}},
   {"brilliant-diamond", {"Brilliant Diamond", "Diamante Brillante"}},
   {"shining-pearl", {"Shining Pearl", "Perla Reluciente"}},
   {"legends-arceus", {"Legends: Arceus", "Leyendas: Arceus"}},
   {"scarlet", {"Scarlet", "Escarlata"}},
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

// "Attack Forme" -> "Deoxys Attack Forme". "Heat Rotom" already has the name of its species.
std::string joinFormName(const std::string &speciesName, const std::string &formName)
{
   const bool hasSpeciesName = formName.find(speciesName) != std::string::npos;
   return hasSpeciesName ? formName : speciesName + " " + formName;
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
   for (const SpecialFormName &entry : kOtherFormNames) {
      if (identifier == entry.identifier) {
         return {speciesName,
                 {joinFormName(speciesName.english, entry.name.english),
                  joinFormName(speciesName.spanish, entry.name.spanish)}};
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
