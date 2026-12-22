#pragma once

#include <string>

namespace api {

// What PokeAPI knows about an alternate form, for what the PoochyDex API lacks.
struct KnownForm {
   const char *identifier;
   // PokeAPI numbers the forms from 10001 on.
   int pokeApiNumber;
   const char *type;
   // Empty when it only has one type.
   const char *type2;
};

// Returns nullptr when the form is not in the table.
const KnownForm *findKnownForm(const std::string &identifier);

} // namespace api
