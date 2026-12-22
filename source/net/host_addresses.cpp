#include "host_addresses.h"

#include <arpa/inet.h>
#include <mutex>
#include <netdb.h>
#include <netinet/in.h>
#include <unordered_map>

namespace host_addresses {

namespace {

std::mutex mutex;
std::unordered_map<std::string, std::string> knownAddresses;

std::string lookUp(const std::string &host)
{
   const hostent *answer = gethostbyname(host.c_str());
   if (!answer || !answer->h_addr_list[0]) return "";
   char address[INET_ADDRSTRLEN] = {};
   if (!inet_ntop(AF_INET, answer->h_addr_list[0], address, sizeof(address))) return "";
   return address;
}

} // namespace

std::string find(const std::string &host)
{
   std::lock_guard<std::mutex> lock(mutex);
   const auto knownAddress = knownAddresses.find(host);
   if (knownAddress != knownAddresses.end()) return knownAddress->second;

   const std::string address = lookUp(host);
   if (!address.empty()) knownAddresses[host] = address;
   return address;
}

void forget(const std::string &host)
{
   std::lock_guard<std::mutex> lock(mutex);
   knownAddresses.erase(host);
}

} // namespace host_addresses
