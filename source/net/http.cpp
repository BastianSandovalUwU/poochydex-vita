#include "http.h"

#include <atomic>
#include <cstring>

#include <openssl/ssl.h>

#include "net/certificates.h"
#include "net/host_addresses.h"
#include "net/network.h"

namespace http {

namespace {

constexpr const char *kUserAgent = "PoochydexVita/0.1 (+libcurl)";
constexpr const char *kSchemeEnd = "://";
constexpr const char *kHttpsPort = "443";
constexpr long kConnectTimeoutSeconds = 10;
constexpr long kTransferTimeoutSeconds = 30;
constexpr long kStatusOk = 200;

std::atomic<bool> abortRequested{false};

size_t appendToBody(char *data, size_t itemSize, size_t itemCount, void *bodyPointer)
{
   size_t byteCount = itemSize * itemCount;
   static_cast<std::string *>(bodyPointer)->append(data, byteCount);
   return byteCount;
}

CURLcode useTrustedStore(CURL *, void *sslContext, void *store)
{
   SSL_CTX_set1_cert_store(static_cast<SSL_CTX *>(sslContext), static_cast<X509_STORE *>(store));
   return CURLE_OK;
}

std::string hostOf(const std::string &url)
{
   const size_t hostStart = url.find(kSchemeEnd) + std::strlen(kSchemeEnd);
   return url.substr(hostStart, url.find('/', hostStart) - hostStart);
}

} // namespace

bool Response::isSuccessful() const
{
   return completed && statusCode == kStatusOk;
}

bool initialize()
{
   abortRequested = false;
   return curl_global_init(CURL_GLOBAL_DEFAULT) == CURLE_OK;
}

void shutdown()
{
   curl_global_cleanup();
}

void requestAbort()
{
   abortRequested = true;
}

Client::Client()
{
   open();
}

Client::~Client()
{
   curl_easy_cleanup(curl);
}

// Also closes the connections that were open.
void Client::open()
{
   curl_easy_cleanup(curl);
   knownLossCount = network::lossCount();
   curl = curl_easy_init();
   if (!curl) return;

   curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errorDetail);
   // The certificates come from useTrustedStore. The default file of libcurl belongs to the system.
   curl_easy_setopt(curl, CURLOPT_CAINFO, nullptr);
   curl_easy_setopt(curl, CURLOPT_CAPATH, nullptr);
   curl_easy_setopt(curl, CURLOPT_SSL_CTX_FUNCTION, useTrustedStore);
   curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
   curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
   curl_easy_setopt(curl, CURLOPT_USERAGENT, kUserAgent);
   curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
   curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "gzip");
   curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, kConnectTimeoutSeconds);
   curl_easy_setopt(curl, CURLOPT_TIMEOUT, kTransferTimeoutSeconds);
   curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
   curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, appendToBody);
   curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
   curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, isCancelled);
   curl_easy_setopt(curl, CURLOPT_XFERINFODATA, this);
}

// Without it, a connection that died while the console slept would take the whole timeout.
int Client::isCancelled(void *client, curl_off_t, curl_off_t, curl_off_t, curl_off_t)
{
   const int knownLossCount = static_cast<Client *>(client)->knownLossCount;
   return abortRequested || network::lossCount() != knownLossCount ? 1 : 0;
}

Response Client::get(const std::string &url)
{
   while (true) {
      if (network::lossCount() != knownLossCount) open();
      Response response = request(url);
      const bool wasCut = !response.completed && network::lossCount() != knownLossCount;
      if (!wasCut || abortRequested || !network::waitForConnection()) return response;
   }
}

Response Client::request(const std::string &url)
{
   Response response;
   if (!curl) {
      response.errorMessage = "curl_easy_init failed";
      return response;
   }

   X509_STORE *trustedStore = certificates::trustedStore(response.errorMessage);
   if (!trustedStore) return response;
   curl_easy_setopt(curl, CURLOPT_SSL_CTX_DATA, trustedStore);

   const std::string host = hostOf(url);
   const std::string address = host_addresses::find(host);
   if (address.empty()) {
      response.errorMessage = "Could not find " + host;
      return response;
   }

   errorDetail[0] = '\0';
   const std::string knownAddress = host + ":" + kHttpsPort + ":" + address;
   curl_slist *knownAddresses = curl_slist_append(nullptr, knownAddress.c_str());
   curl_easy_setopt(curl, CURLOPT_RESOLVE, knownAddresses);
   curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
   curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response.body);

   CURLcode resultCode = curl_easy_perform(curl);
   curl_easy_setopt(curl, CURLOPT_RESOLVE, nullptr);
   curl_slist_free_all(knownAddresses);
   if (resultCode != CURLE_OK) {
      // The host may have moved, or the console may be on another network.
      host_addresses::forget(host);
      response.errorMessage = errorDetail[0] ? errorDetail : curl_easy_strerror(resultCode);
      response.errorMessage += " [" + std::to_string((int)resultCode) + "]";
      return response;
   }

   response.completed = true;
   curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response.statusCode);
   if (!response.isSuccessful()) {
      response.errorMessage = "HTTP " + std::to_string(response.statusCode);
   }
   return response;
}

} // namespace http
