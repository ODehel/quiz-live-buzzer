#ifndef STARTUP_MODE_SELECTOR_H
#define STARTUP_MODE_SELECTOR_H

#include <optional>
#include "BuzzerConfiguration.h"
#include "ConfigurationStore.h"
#include "PowerOnButton.h"
#include "StationConnection.h"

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

    std::optional<BuzzerConfiguration> ConfigurationToPlay()
    {
        const std::optional<BuzzerConfiguration> configuration = store.Load();
        if (!configuration || powerOnButton.IsHeld())
            return std::nullopt;
        stationConnection.Connect(configuration->wifiSsid, configuration->wifiPassword);
        return configuration;
    }
};

#endif
