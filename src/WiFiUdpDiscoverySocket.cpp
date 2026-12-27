#include "WiFiUdpDiscoverySocket.h"

void WiFiUdpDiscoverySocket::Open()
{
    udp.begin(0); // un port local quelconque, choisi par la pile
}

void WiFiUdpDiscoverySocket::Broadcast(const std::string &content, uint16_t port)
{
    if (!udp.beginPacket(IPAddress(255, 255, 255, 255), port))
        return;
    udp.write(reinterpret_cast<const uint8_t *>(content.data()), content.size());
    udp.endPacket();
}

std::optional<Datagram> WiFiUdpDiscoverySocket::Receive()
{
    const int size = udp.parsePacket();
    if (size <= 0)
        return std::nullopt;
    Datagram datagram;
    datagram.content.resize(static_cast<size_t>(size));
    udp.read(datagram.content.data(), datagram.content.size());
    datagram.sourceAddress = udp.remoteIP().toString().c_str();
    return datagram;
}

void WiFiUdpDiscoverySocket::Close()
{
    udp.stop();
}
