#ifndef HUB_ADDRESS_H
#define HUB_ADDRESS_H

#include <cstdint>
#include <string>

// L'adresse du hub trouvée sur le réseau (US-FW-023 CA-3) : celle du login et du WebSocket (CA-6).
struct HubAddress
{
    std::string host;
    uint16_t port{};

    bool operator==(const HubAddress &other) const
    {
        return host == other.host && port == other.port;
    }
};

#endif
