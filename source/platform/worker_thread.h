#pragma once

namespace platform {

// New threads start with the priority of the main loop and would take turns with it. Calling this
// first lets the main loop interrupt them, so downloads and decoding never cost a frame.
void lowerCurrentThreadPriority();

} // namespace platform
