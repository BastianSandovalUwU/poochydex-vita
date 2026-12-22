#include "pokemon_labels.h"

#include <cstdio>

namespace ui {

namespace {

constexpr int kNumberLabelSize = 16;
constexpr int kTenthsPerUnit = 10;
// In the games nobody knows how much the Gigantamax forms weigh. PokeAPI says 1000 kg.
constexpr int kUnknownWeight = 10000;
constexpr const char *kUnknownWeightLabel = "????.? kg";

std::string formatTenths(int tenths, const char *unit)
{
   return std::to_string(tenths / kTenthsPerUnit) + "." + std::to_string(tenths % kTenthsPerUnit) +
          " " + unit;
}

} // namespace

std::string formatNumber(int number)
{
   char label[kNumberLabelSize];
   std::snprintf(label, sizeof(label), "#%04d", number);
   return label;
}

std::string formatHeight(int decimeters)
{
   return formatTenths(decimeters, "m");
}

std::string formatWeight(int hectograms)
{
   return hectograms == kUnknownWeight ? kUnknownWeightLabel : formatTenths(hectograms, "kg");
}

} // namespace ui
