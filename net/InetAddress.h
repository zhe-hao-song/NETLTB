#ifndef NETLIB_NET_INETADDRESS_H
#define NETLIB_NET_INETADDRESS_H

#include "base/Types.h"
#include <netinet/in.h>

class InetAddress
{
public:
    explicit InetAddress(uint16_t port = 0, bool loopbackOnly = false, bool ipv6 = false);
    InetAddress(string ip, uint16_t port, bool ipv6 = false);
    explicit InetAddress(const struct sockaddr_in& addr) : addr_(addr) {}
    explicit InetAddress(const struct sockaddr_in6& addr6) : addr6_(addr6), ipv6_(true) {}

    sa_family_t family() const { return ipv6_ ? AF_INET6 : AF_INET; }
    string toIp() const;
    string toIpPort() const;
    uint16_t port() const;

    const struct sockaddr* getSockAddr() const
    {
        return ipv6_ ? static_cast<const struct sockaddr*>(static_cast<const void*>(&addr6_))
                     : static_cast<const struct sockaddr*>(static_cast<const void*>(&addr_));
    }

    void setSockAddrInet6(const struct sockaddr_in6& addr6)
    {
        addr6_ = addr6;
        ipv6_ = true;
    }

    socklen_t getSockLen() const
    {
        return ipv6_ ? sizeof(addr6_) : sizeof(addr_);
    }

    uint32_t ipv4NetEndian() const;
    uint16_t portNetEndian() const { return addr_.sin_port; }

    static bool resolve(const string& hostname, InetAddress* result);

private:
    union
    {
        struct sockaddr_in addr_;
        struct sockaddr_in6 addr6_;
    };
    bool ipv6_ = false;
};

#endif
