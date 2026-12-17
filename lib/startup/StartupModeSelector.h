#ifndef STARTUP_MODE_SELECTOR_H
#define STARTUP_MODE_SELECTOR_H

#include <optional>
#include "BuzzerConfiguration.h"
#include "ConfigurationStore.h"
#include "PowerOnButton.h"
#include "StationConnection.h"

// Le choix du démarrage (US-FW-022 CA-8 à CA-11) : jouer avec la configuration enregistrée, ou entrer en mode configuration (sans valeur).
// Dans l'ordre : sans configuration valide, le Wi-Fi n'est pas essayé (CA-9) ; le bouton rouge tenu à l'allumage est lu avant le Wi-Fi (CA-10) ;
// le Wi-Fi non connecté 30 s après `WiFi.begin` (CA-11). Appelé une fois, dans `setup()`.
class StartupModeSelector
{
private:
    ConfigurationStore &store;
    PowerOnButton &powerOnButton;
    StationConnection &stationConnection;

public:
    StartupModeSelector(ConfigurationStore &store, PowerOnButton &powerOnButton, StationConnection &stationConnection)
        : store(store), powerOnButton(powerOnButton), stationConnection(stationConnection)
    {
    }

    // La configuration avec laquelle jouer, son Wi-Fi connecté ; sans valeur : le mode configuration.
    std::optional<BuzzerConfiguration> ConfigurationToPlay()
    {
        const std::optional<BuzzerConfiguration> configuration = store.Load();
        if (!configuration || powerOnButton.IsHeld() || !stationConnection.Connect(configuration->wifiSsid, configuration->wifiPassword))
            return std::nullopt;
        return configuration;
    }
};

#endif
