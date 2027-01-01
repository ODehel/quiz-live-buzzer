#ifndef HUB_DISCOVERY_H
#define HUB_DISCOVERY_H

#include <optional>
#include "HubAddress.h"
#include "HubSearch.h"
#include "Sleeper.h"
#include "StationConnection.h"

// La recherche du hub au démarrage (US-FW-023) : sans fin, jusqu'à la première réponse valide.
// Bloquant, comme tout `setup()` (US-FW-005 CA-11). Un Wi-Fi perdu est attendu, puis la recherche reprend (CA-7).
class HubDiscovery
{
private:
    HubSearch &hubSearch;
    StationConnection &stationConnection;
    Sleeper &sleeper;

    // L'intervalle entre deux lectures de la socket.
    static constexpr unsigned long PollMilliseconds = 100;

public:
    HubDiscovery(HubSearch &hubSearch, StationConnection &stationConnection, Sleeper &sleeper)
        : hubSearch(hubSearch), stationConnection(stationConnection), sleeper(sleeper)
    {
    }

    HubAddress Find()
    {
        while (true)
        {
            stationConnection.WaitUntilConnected();
            const std::optional<HubAddress> hub = hubSearch.Poll();
            if (hub)
            {
                hubSearch.Stop();
                return *hub;
            }
            sleeper.Sleep(PollMilliseconds);
        }
    }
};

#endif
