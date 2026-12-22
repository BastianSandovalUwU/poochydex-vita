#pragma once

#include <string>

namespace api {

enum class FailureReason {
   NoConnection,
   RequestFailed,
   UnexpectedResponse,
};

// Why something could not be loaded.
struct LoadFailure {
   FailureReason reason = FailureReason::NoConnection;
   // What curl or the server answered, always in English. Empty unless the request failed.
   std::string technicalDetail;
};

} // namespace api
