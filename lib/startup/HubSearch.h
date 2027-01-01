#ifndef HUB_SEARCH_H
#define HUB_SEARCH_H

#include <cstdint>
#include <optional>
#include "Clock.h"
#include "DiscoverySocket.h"
#include "HubAddress.h"
#include "HubAnswer.h"

// La recherche du hub sur le réseau, sans bloquer (US-FW-023) : chaque `Poll` diffuse la demande si la dernière a plus d'une seconde, puis lit les paquets arrivés.
// La socket s'ouvre au premier `Poll` et se ferme à `Stop` ; un `Poll` suivant commence une nouvelle recherche.
class HubSearch
{
private:
    DiscoverySocket &socket;
    Clock &clock;
    bool isOpen = false;
    std::optional<unsigned long> askedAt;

    // Le contrat du hub (US-023 du hub) : le port UDP et le texte de la demande.
    static constexpr uint16_t Port = 47000;
    static constexpr const char *Request = "BUZZOLIVE?HUB";
    // Entre deux demandes, au moins (CA-2).
    static constexpr unsigned long RequestMilliseconds = 1000;

    void AskWhenDue()
    {
        const unsigned long now = clock.NowMilliseconds();
        if (askedAt && now - *askedAt < RequestMilliseconds)
            return;
        askedAt = now;
        socket.Broadcast(Request, Port);
    }

    // Le hub de la première réponse valide parmi les paquets arrivés (CA-4, CA-5).
    std::optional<HubAddress> ReceivedHub()
    {
        while (const std::optional<Datagram> datagram = socket.Receive())
        {
            const std::optional<HubAddress> hub = HubAddressIn(*datagram);
            if (hub)
                return hub;
        }
        return std::nullopt;
    }

public:
    HubSearch(DiscoverySocket &socket, Clock &clock) : socket(socket), clock(clock)
    {
    }

    std::optional<HubAddress> Poll()
    {
        if (!isOpen)
            socket.Open();
        isOpen = true;
        AskWhenDue();
        return ReceivedHub();
    }

    void Stop()
    {
        if (!isOpen)
            return;
        socket.Close();
        isOpen = false;
        askedAt.reset();
    }
};

#endif
