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

// Only for the network test, to compare both.
enum class CertificateSource {
   File,
   Memory,
};

// Only for the network test. Zero when the connection was already open.
struct ConnectionTime {
   int tcpMilliseconds = 0;
   int tlsMilliseconds = 0;
};

bool initialize();
void shutdown();
void requestAbort();

// Keeps its connection open between requests to the same host, so only the first one pays for
// the TLS handshake. Each worker thread needs its own client.
class Client {
public:
   explicit Client(CertificateSource certificateSource = CertificateSource::File);
   ~Client();
   Client(const Client &) = delete;
   Client &operator=(const Client &) = delete;

   // Blocking: call only from a worker thread, never from the main loop.
   Response get(const std::string &url);

   ConnectionTime lastConnectionTime() const;

private:
   CURL *curl;
   char errorDetail[CURL_ERROR_SIZE] = {0};
};

} // namespace http
