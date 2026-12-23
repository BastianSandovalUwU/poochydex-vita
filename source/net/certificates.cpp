#include "certificates.h"

#include <memory>
#include <mutex>

#include <openssl/bio.h>
#include <openssl/err.h>
#include <openssl/pem.h>

// They are in data/cacert.S.
extern "C" const char embedded_certificates[];
extern "C" const char embedded_certificates_end[];

namespace certificates {

namespace {

constexpr size_t kErrorTextBytes = 160;

struct BioDeleter {
   void operator()(BIO *bio) const { BIO_free(bio); }
};
struct CertificateDeleter {
   void operator()(X509 *certificate) const { X509_free(certificate); }
};
struct StoreDeleter {
   void operator()(X509_STORE *store) const { X509_STORE_free(store); }
};
using StorePointer = std::unique_ptr<X509_STORE, StoreDeleter>;

std::mutex storeMutex;
StorePointer sharedStore;

std::string describeLastError()
{
   char errorText[kErrorTextBytes];
   ERR_error_string_n(ERR_peek_last_error(), errorText, sizeof(errorText));
   return errorText;
}

StorePointer readStore(std::string &failure)
{
   const int byteCount = (int)(embedded_certificates_end - embedded_certificates);
   const std::unique_ptr<BIO, BioDeleter> reader(
      BIO_new_mem_buf(embedded_certificates, byteCount));
   StorePointer store(X509_STORE_new());
   if (!reader || !store) {
      failure = "Could not prepare the certificates: " + describeLastError();
      return nullptr;
   }

   // One with a wrong content does not stop the others. libcurl would discard all of them.
   int certificateCount = 0;
   int pendingBytes = byteCount;
   int previousPendingBytes = 0;
   // When OpenSSL runs out of resources, it does not advance.
   while (pendingBytes > 0 && pendingBytes != previousPendingBytes) {
      const std::unique_ptr<X509, CertificateDeleter> certificate(
         PEM_read_bio_X509(reader.get(), nullptr, nullptr, nullptr));
      if (certificate && X509_STORE_add_cert(store.get(), certificate.get())) ++certificateCount;
      previousPendingBytes = pendingBytes;
      pendingBytes = (int)BIO_pending(reader.get());
   }
   if (certificateCount == 0 || pendingBytes > 0) {
      failure = "Only " + std::to_string(certificateCount) +
                " certificates could be read: " + describeLastError();
      store.reset();
   } else {
      // The same options that libcurl gives to its own store.
      X509_STORE_set_flags(store.get(), X509_V_FLAG_TRUSTED_FIRST | X509_V_FLAG_PARTIAL_CHAIN);
   }
   ERR_clear_error();
   return store;
}

} // namespace

X509_STORE *trustedStore(std::string &failure)
{
   std::lock_guard<std::mutex> lock(storeMutex);
   if (!sharedStore) sharedStore = readStore(failure);
   return sharedStore.get();
}

} // namespace certificates
