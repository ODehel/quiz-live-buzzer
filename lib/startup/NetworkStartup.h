#ifndef NETWORK_STARTUP_H
#define NETWORK_STARTUP_H

#include <optional>
#include "BuzzerConfiguration.h"
#include "ConfigurationStore.h"
#include "HubAddress.h"
#include "HubDiscovery.h"
#include "PairingScreenDisplay.h"
#include "StationConnection.h"

// Le réseau rejoint : la configuration avec laquelle le buzzer joue et le hub qui a répondu.
struct JoinedNetwork
{
    BuzzerConfiguration configuration;
    HubAddress hub;
};

// Le démarrage jusqu'au hub (US-FW-022 CA-8, CA-9, CA-11 ; US-FW-023 CA-6) : la configuration lue, le Wi-Fi rejoint, le hub trouvé ; les deux attentes sont sans fin.
// Sans configuration valide : l'écran d'appairage, sans Wi-Fi, et aucune valeur (US-FW-024 CA-8).
class NetworkStartup
{
private:
    ConfigurationStore &store;
    StationConnection &stationConnection;
    HubDiscovery &hubDiscovery;
    PairingScreenDisplay &pairingScreenDisplay;

public:
    NetworkStartup(ConfigurationStore &store, StationConnection &stationConnection, HubDiscovery &hubDiscovery, PairingScreenDisplay &pairingScreenDisplay)
        : store(store), stationConnection(stationConnection), hubDiscovery(hubDiscovery), pairingScreenDisplay(pairingScreenDisplay)
    {
    }

    std::optional<JoinedNetwork> Run()
    {
        const std::optional<BuzzerConfiguration> configuration = store.Load();
        if (!configuration)
        {
            pairingScreenDisplay.Show();
            return std::nullopt;
        }
        stationConnection.Join(configuration->wifiSsid, configuration->wifiPassword);
        return JoinedNetwork{*configuration, hubDiscovery.Find()};
    }
};

#endif
