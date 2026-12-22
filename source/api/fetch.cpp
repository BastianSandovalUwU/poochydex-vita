#include "fetch.h"

#include <utility>

#include "net/http.h"

namespace api {

bool fetch(http::Client &client, const std::string &url, std::string &responseBody,
           std::optional<LoadFailure> &failure)
{
   http::Response response = client.get(url);
   if (!response.isSuccessful()) {
      failure = LoadFailure{FailureReason::RequestFailed, response.errorMessage};
      return false;
   }
   responseBody = std::move(response.body);
   return true;
}

} // namespace api
