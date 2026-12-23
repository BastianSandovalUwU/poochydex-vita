#pragma once

#include <string>
#include <vector>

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

// The forms that belong to no filter of the list, like "rotom-heat".
struct OtherForm {
   int speciesNumber;
   KnownForm form;
};

// Without the ones that look the same as another one, like the totems, and the ones that have no
// Home model.
const std::vector<OtherForm> &otherForms();

// Returns nullptr when the form is in no table.
const KnownForm *findKnownForm(const std::string &identifier);

// PokeAPI has the shiny Home model of all the other forms.
bool hasShinyModel(const KnownForm &form);

} // namespace api
