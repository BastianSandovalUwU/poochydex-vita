#pragma once

#include <optional>
#include <string>

#include "api/load_failure.h"

namespace http {
class Client;
}

namespace api {

// Blocks until the response arrives. Returns false and says why when it is not a successful one.
bool fetch(http::Client &client, const std::string &url, std::string &responseBody,
           std::optional<LoadFailure> &failure);

} // namespace api
