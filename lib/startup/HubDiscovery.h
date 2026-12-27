#ifndef HUB_DISCOVERY_H
#define HUB_DISCOVERY_H

#include <cstdint>
#include <optional>
#include "Clock.h"
#include "DiscoverySocket.h"
#include "HubAddress.h"
#include "HubAnswer.h"
#include "Sleeper.h"
#include "StationConnection.h"

// Cherche le hub sur le réseau (US-FW-023) : la demande diffusée une fois par seconde, sans fin, jusqu'à la première réponse valide.
// Bloquant, comme tout `setup()` (US-FW-005 CA-11). Un Wi-Fi perdu est attendu, puis la recherche reprend (CA-7).
class HubDiscovery
{
private:
    DiscoverySocket &socket;
    StationConnection &stationConnection;
    Clock &clock;
    Sleeper &sleeper;

    // Le contrat du hub (US-023 du hub) : le port UDP et le texte de la demande.
    static constexpr uint16_t Port = 47000;
    static constexpr const char *Request = "BUZZOLIVE?HUB";
    // Entre deux demandes, au moins (CA-2).
    static constexpr unsigned long RequestMilliseconds = 1000;
    // L'intervalle entre deux lectures de la socket.
    static constexpr unsigned long PollMilliseconds = 100;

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
    HubDiscovery(DiscoverySocket &socket, StationConnection &stationConnection, Clock &clock, Sleeper &sleeper)
        : socket(socket), stationConnection(stationConnection), clock(clock), sleeper(sleeper)
    {
    }

    HubAddress Find()
    {
        socket.Open();
        std::optional<unsigned long> askedAt;
        std::optional<HubAddress> hub;
        while (!hub)
        {
            stationConnection.WaitUntilConnected();
            if (!askedAt || clock.NowMilliseconds() - *askedAt >= RequestMilliseconds)
            {
                askedAt = clock.NowMilliseconds();
                socket.Broadcast(Request, Port);
            }
            sleeper.Sleep(PollMilliseconds);
            hub = ReceivedHub();
        }
        socket.Close();
        return *hub;
    }
};

#endif
