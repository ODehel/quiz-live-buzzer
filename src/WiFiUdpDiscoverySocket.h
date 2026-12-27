#ifndef WIFI_UDP_DISCOVERY_SOCKET_H
#define WIFI_UDP_DISCOVERY_SOCKET_H

#include <WiFiUdp.h>
#include "DiscoverySocket.h"

// La socket de la recherche du hub sur `WiFiUDP` (US-FW-023). Une ouverture ou un envoi en échec n'est pas signalé : la demande suivante part 1 s après.
class WiFiUdpDiscoverySocket : public DiscoverySocket
{
private:
    WiFiUDP udp;

public:
    void Open() override;
    void Broadcast(const std::string &content, uint16_t port) override;
    std::optional<Datagram> Receive() override;
    void Close() override;
};

#endif
