#include "http.h"

#include <atomic>
#include <cstdio>
#include <cstring>

#include "net/host_addresses.h"

namespace http {

namespace {

constexpr const char *kUserAgent = "PoochydexVita/0.1 (+libcurl)";
constexpr const char *kCertificateFile = "app0:cacert.pem";
constexpr const char *kSchemeEnd = "://";
constexpr const char *kHttpsPort = "443";
constexpr long kConnectTimeoutSeconds = 10;
constexpr long kTransferTimeoutSeconds = 30;
constexpr long kStatusOk = 200;
constexpr int kMicrosecondsPerMillisecond = 1000;
constexpr size_t kReadBlockBytes = 16 * 1024;

std::atomic<bool> abortRequested{false};
std::string certificatesInMemory;

size_t appendToBody(char *data, size_t itemSize, size_t itemCount, void *bodyPointer)
{
   size_t byteCount = itemSize * itemCount;
   static_cast<std::string *>(bodyPointer)->append(data, byteCount);
   return byteCount;
}

int cancelIfAbortRequested(void *, curl_off_t, curl_off_t, curl_off_t, curl_off_t)
{
   return abortRequested.load() ? 1 : 0;
}

std::string hostOf(const std::string &url)
{
   const size_t hostStart = url.find(kSchemeEnd) + std::strlen(kSchemeEnd);
   return url.substr(hostStart, url.find('/', hostStart) - hostStart);
}

std::string readCertificates()
{
   std::string certificates;
   FILE *file = std::fopen(kCertificateFile, "rb");
   if (!file) return certificates;
   char block[kReadBlockBytes];
   while (const size_t byteCount = std::fread(block, 1, sizeof(block), file)) {
      certificates.append(block, byteCount);
   }
   std::fclose(file);
   return certificates;
}

void useCertificates(CURL *curl, CertificateSource source)
{
   // The default of the library is a file of the system with old certificates.
   curl_easy_setopt(curl, CURLOPT_CAPATH, nullptr);
   if (source == CertificateSource::File) {
      // With a file, libcurl keeps the certificates that it has read for the next connections.
      curl_easy_setopt(curl, CURLOPT_CAINFO, kCertificateFile);
      return;
   }
   curl_blob certificateBundle{};
   certificateBundle.data = &certificatesInMemory[0];
   certificateBundle.len = certificatesInMemory.size();
   certificateBundle.flags = CURL_BLOB_NOCOPY;
   curl_easy_setopt(curl, CURLOPT_CAINFO, nullptr);
   curl_easy_setopt(curl, CURLOPT_CAINFO_BLOB, &certificateBundle);
}

} // namespace

bool Response::isSuccessful() const
{
   return completed && statusCode == kStatusOk;
}

bool initialize()
{
   abortRequested = false;
   certificatesInMemory = readCertificates();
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

Client::Client(CertificateSource certificateSource)
   : curl(curl_easy_init())
{
   if (!curl) return;

   useCertificates(curl, certificateSource);
   curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errorDetail);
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
   curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, cancelIfAbortRequested);
}

Client::~Client()
{
   curl_easy_cleanup(curl);
}

Response Client::get(const std::string &url)
{
   Response response;
   if (!curl) {
      response.errorMessage = "curl_easy_init failed";
      return response;
   }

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

ConnectionTime Client::lastConnectionTime() const
{
   curl_off_t connectedMicroseconds = 0;
   curl_off_t securedMicroseconds = 0;
   curl_easy_getinfo(curl, CURLINFO_CONNECT_TIME_T, &connectedMicroseconds);
   curl_easy_getinfo(curl, CURLINFO_APPCONNECT_TIME_T, &securedMicroseconds);
   if (securedMicroseconds <= connectedMicroseconds) return {};
   return {(int)(connectedMicroseconds / kMicrosecondsPerMillisecond),
           (int)((securedMicroseconds - connectedMicroseconds) / kMicrosecondsPerMillisecond)};
}

} // namespace http
