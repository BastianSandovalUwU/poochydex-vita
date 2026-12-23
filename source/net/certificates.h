#pragma once

#include <string>

#include <openssl/x509.h>

// The certificates that the servers are checked with. They are embedded in the executable.
namespace certificates {

// Shared by all the connections, because reading them takes a while: the first call blocks. Returns
// nullptr when they cannot be read, with the reason.
X509_STORE *trustedStore(std::string &failure);

} // namespace certificates
