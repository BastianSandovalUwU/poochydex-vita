#pragma once

#include "api/load_failure.h"
#include "gfx/renderer.h"
#include "localization/language.h"
#include "ui/touch_buttons.h"

namespace ui {

// Explains why something could not be loaded and how to try again, in the center of the area.
void drawFailureMessage(gfx::Renderer &renderer, TouchButtons &touchButtons,
                        const api::LoadFailure &failure, localization::Language language,
                        const SDL_FRect &area);

} // namespace ui
