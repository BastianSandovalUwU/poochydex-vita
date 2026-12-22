#include <arpa/inet.h>
#include <cerrno>

#include <psp2/net/net.h>

// Takes the place of the one of VitaSDK, which answers -1 instead of 0 when the text is not an
// address. libcurl then takes the name of a host for an address, does not send it in the TLS
// handshake, and rejects its certificate.
extern "C" int inet_pton(int family, const char *text, void *address)
{
   if (family != AF_INET) {
      errno = EAFNOSUPPORT;
      return -1;
   }
   return sceNetInetPton(SCE_NET_AF_INET, text, address) > 0 ? 1 : 0;
}
