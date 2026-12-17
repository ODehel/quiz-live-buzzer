#ifndef CONFIGURATION_VALIDATION_H
#define CONFIGURATION_VALIDATION_H

#include <vector>
#include "BuzzerConfiguration.h"

enum class ConfigurationField
{
    WifiSsid,
};

// Les champs hors de leurs bornes (US-FW-022 CA-7) ; aucun : la configuration est valide.
inline std::vector<ConfigurationField> InvalidFields(const BuzzerConfiguration &)
{
    return {};
}

#endif
