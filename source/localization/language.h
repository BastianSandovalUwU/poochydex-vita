#pragma once

#include <string>

namespace localization {

enum class Language {
   Spanish,
   English,
};

// A text written by the app itself.
struct Text {
   const char *english;
   const char *spanish;

   constexpr const char *in(Language language) const
   {
      return language == Language::Spanish ? spanish : english;
   }
};

// A text that comes with the data. Both languages are kept, so that changing the language does
// not need the network.
struct LocalizedText {
   std::string english;
   std::string spanish;

   // PokeAPI may take a while to translate new Pokemon: until then they are shown in English.
   const std::string &in(Language language) const
   {
      return language == Language::Spanish && !spanish.empty() ? spanish : english;
   }
};

} // namespace localization
