#pragma once

#include <string>

#include <curl/curl.h>

namespace http {

struct Response {
   bool completed = false;
   long statusCode = 0;
   std::string body;
   std::string errorMessage;

   bool isSuccessful() const;
};

bool initialize();
void shutdown();
void requestAbort();

// Keeps its connection open between requests to the same host, so only the first one pays for
// the TLS handshake. Each worker thread needs its own client.
class Client {
public:
   Client();
   ~Client();
   Client(const Client &) = delete;
   Client &operator=(const Client &) = delete;

   // Blocking: call only from a worker thread, never from the main loop. A request that was cut
   // because the console slept is made again on its own.
   Response get(const std::string &url);

private:
   void open();
   Response request(const std::string &url);
   static int isCancelled(void *client, curl_off_t, curl_off_t, curl_off_t, curl_off_t);

   CURL *curl = nullptr;
   // The one of network::lossCount() when the connections were opened.
   int knownLossCount = 0;
   char errorDetail[CURL_ERROR_SIZE] = {0};
};

} // namespace http
