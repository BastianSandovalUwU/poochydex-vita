#pragma once

#include <string>

#include "api/evolution_family.h"
#include "localization/language.h"

namespace ui {

// "Level 20, by night" or "Nivel 20, de noche"
std::string describeEvolution(const api::EvolutionMethod &method, localization::Language language);

} // namespace ui
