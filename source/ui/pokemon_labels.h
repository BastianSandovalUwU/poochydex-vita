#pragma once

#include <string>

namespace ui {

// 25 -> "#0025"
std::string formatNumber(int number);

// 17 -> "1.7 m"
std::string formatHeight(int decimeters);

// 905 -> "90.5 kg"
std::string formatWeight(int hectograms);

} // namespace ui
