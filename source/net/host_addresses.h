#pragma once

#include <string>

// The addresses of the hosts. The libcurl of VitaSDK asks for them with gethostbyname, which keeps
// its answer in static memory: two threads that ask at the same time can get the address of the
// other one. Here they take turns.
namespace host_addresses {

// Blocking the first time. Returns an empty text when the host cannot be found.
std::string find(const std::string &host);

// The next time it is asked for again.
void forget(const std::string &host);

} // namespace host_addresses
