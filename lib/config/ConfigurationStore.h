#ifndef CONFIGURATION_STORE_H
#define CONFIGURATION_STORE_H

#include <optional>
#include "BuzzerConfiguration.h"
#include "ConfigurationStorage.h"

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
        return std::nullopt;
    }

    void Save(const BuzzerConfiguration &)
    {
    }
};

#endif
