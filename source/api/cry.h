#pragma once

#include <string>

namespace api {

enum class CryKind {
   Current,
   // The one of the older games. Only the Pokemon of the first five generations have it.
   Old,
};

struct Cry {
   std::string pokeApiName;
   CryKind kind = CryKind::Current;
};

} // namespace api
