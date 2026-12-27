#ifndef DISCOVERY_SOCKET_H
#define DISCOVERY_SOCKET_H

#include <cstdint>
#include <optional>
#include <string>

// Un paquet reçu : son contenu entier et l'adresse qui l'a envoyé.
struct Datagram
{
    std::string content;
    std::string sourceAddress;
};

// La socket UDP de la recherche du hub (`WiFiUDP` en production, US-FW-023 CA-1) : ouverte une fois sur un port local quelconque, elle diffuse la demande et reçoit la réponse.
class DiscoverySocket
{
public:
    virtual ~DiscoverySocket() = default;
    virtual void Open() = 0;
    // Vers toutes les machines du réseau (`255.255.255.255`), sur le port donné.
    virtual void Broadcast(const std::string &content, uint16_t port) = 0;
    // Le prochain paquet reçu, sans attendre ; aucun : sans valeur.
    virtual std::optional<Datagram> Receive() = 0;
    virtual void Close() = 0;
};

#endif
