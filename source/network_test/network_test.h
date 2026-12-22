#pragma once

#include <atomic>
#include <functional>
#include <string>

namespace network_test {

using AddLine = std::function<void(const std::string &)>;

// The longest time between two frames of the main loop, which writes it, while the test runs.
extern std::atomic<int> longestFrameMilliseconds;

// Stage 1 of the plan: gets something from each host, and then many things from several threads at
// the same time. Blocking: call it from its own thread.
void run(const AddLine &addLine);

} // namespace network_test
