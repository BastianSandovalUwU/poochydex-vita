#pragma once

#include <cstdint>
#include <string>

// Files saved under ux0:data/poochydex/. Every path is relative to that folder.
// Without a memory card every read and write fails and the app keeps working from the network.
namespace cache {

constexpr const char *kImageFolder = "images";
constexpr const char *kPokemonFolder = "pokemon";
constexpr const char *kAbilityFolder = "abilities";
constexpr const char *kEvolutionFolder = "evolutions";
constexpr const char *kCryFolder = "cries";

void initialize();

// Both block on the memory card: never call them from the main loop.
bool readFile(const std::string &relativePath, std::string &contents,
              size_t maximumBytes = SIZE_MAX);
bool writeFile(const std::string &relativePath, const std::string &contents);

} // namespace cache
