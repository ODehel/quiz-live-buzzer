#ifndef CONFIGURATION_STORE_H
#define CONFIGURATION_STORE_H

#include <ArduinoJson.h>
#include <optional>
#include <string>
#include "BuzzerConfiguration.h"
#include "ConfigurationStorage.h"
#include "ConfigurationValidation.h"

// Lit et enregistre la configuration du buzzer dans son stockage (US-FW-022 CA-8, CA-17).
class ConfigurationStore
{
private:
    ConfigurationStorage &storage;

public:
    explicit ConfigurationStore(ConfigurationStorage &storage) : storage(storage)
    {
    }

    std::optional<BuzzerConfiguration> Load()
    {
        JsonDocument document;
        if (deserializeJson(document, storage.Read().value_or("")))
            return std::nullopt;
        const BuzzerConfiguration configuration{document["wifiSsid"] | "", document["wifiPassword"] | "", document["hubHost"] | "",
                                                document["hubPort"] | 0, document["accountName"] | "", document["accountPassword"] | ""};
        if (!InvalidFields(configuration).empty())
            return std::nullopt;
        return configuration;
    }

    void Save(const BuzzerConfiguration &configuration)
    {
        JsonDocument document;
        document["wifiSsid"] = configuration.wifiSsid;
        document["wifiPassword"] = configuration.wifiPassword;
        document["hubHost"] = configuration.hubHost;
        document["hubPort"] = configuration.hubPort;
        document["accountName"] = configuration.accountName;
        document["accountPassword"] = configuration.accountPassword;
        std::string block;
        serializeJson(document, block);
        storage.Write(block);
    }
};

#endif
