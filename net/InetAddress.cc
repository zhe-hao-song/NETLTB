#include "InetAddress.h"
#include <string.h>
#include <strings.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <cassert>

static const in_addr_t kInaddrAny = INADDR_ANY;
static const in_addr_t kInaddrLoopback = INADDR_LOOPBACK;

InetAddress::InetAddress(uint16_t port, bool loopbackOnly, bool ipv6)
{
    if (ipv6)
    {
        bzero(&addr6_, sizeof(addr6_));
        addr6_.sin6_family = AF_INET6;
        in6_addr ip = loopbackOnly ? in6addr_loopback : in6addr_any;
        addr6_.sin6_addr = ip;
        addr6_.sin6_port = htons(port);
        ipv6_ = true;
    }
    else
    {
        bzero(&addr_, sizeof(addr_));
        addr_.sin_family = AF_INET;
        in_addr_t ip = loopbackOnly ? kInaddrLoopback : kInaddrAny;
        addr_.sin_addr.s_addr = htonl(ip);
        addr_.sin_port = htons(port);
    }
}

InetAddress::InetAddress(string ip, uint16_t port, bool ipv6)
{
    if (ipv6 || strchr(ip.c_str(), ':'))
    {
        bzero(&addr6_, sizeof(addr6_));
        addr6_.sin6_family = AF_INET6;
        addr6_.sin6_port = htons(port);
        if (::inet_pton(AF_INET6, ip.c_str(), &addr6_.sin6_addr) <= 0)
        {
            ipv6_ = false;
        }
        else
        {
            ipv6_ = true;
        }
    }
    else
    {
        bzero(&addr_, sizeof(addr_));
        addr_.sin_family = AF_INET;
        addr_.sin_port = htons(port);
        if (::inet_pton(AF_INET, ip.c_str(), &addr_.sin_addr) <= 0)
        {
            addr_.sin_addr.s_addr = htonl(kInaddrAny);
        }
    }
}

string InetAddress::toIp() const
{
    char buf[64] = "";
    if (ipv6_)
    {
        ::inet_ntop(AF_INET6, &addr6_.sin6_addr, buf, sizeof(buf));
    }
    else
    {
        ::inet_ntop(AF_INET, &addr_.sin_addr, buf, sizeof(buf));
    }
    return buf;
}

string InetAddress::toIpPort() const
{
    char buf[96] = "";
    if (ipv6_)
    {
        snprintf(buf, sizeof(buf), "[%s]:%u", toIp().c_str(), port());
    }
    else
    {
        snprintf(buf, sizeof(buf), "%s:%u", toIp().c_str(), port());
    }
    return buf;
}

uint16_t InetAddress::port() const
{
    return ntohs(ipv6_ ? addr6_.sin6_port : addr_.sin_port);
}

uint32_t InetAddress::ipv4NetEndian() const
{
    assert(!ipv6_);
    return addr_.sin_addr.s_addr;
}

bool InetAddress::resolve(const string& hostname, InetAddress* result)
{
    assert(result != NULL);
    struct addrinfo* answer = NULL;
    struct addrinfo hint;
    bzero(&hint, sizeof(hint));
    hint.ai_family = AF_UNSPEC;
    hint.ai_socktype = SOCK_STREAM;

    int ret = ::getaddrinfo(hostname.c_str(), NULL, &hint, &answer);
    if (ret == 0 && answer != NULL)
    {
        if (answer->ai_family == AF_INET6)
        {
            result->ipv6_ = true;
            result->addr6_ = *reinterpret_cast<struct sockaddr_in6*>(answer->ai_addr);
        }
        else
        {
            result->ipv6_ = false;
            result->addr_ = *reinterpret_cast<struct sockaddr_in*>(answer->ai_addr);
        }
        ::freeaddrinfo(answer);
        return true;
    }
    return false;
}
