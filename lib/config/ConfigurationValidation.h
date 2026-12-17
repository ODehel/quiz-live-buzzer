#ifndef CONFIGURATION_VALIDATION_H
#define CONFIGURATION_VALIDATION_H

#include <cstddef>
#include <string>
#include <vector>
#include "BuzzerConfiguration.h"

enum class ConfigurationField
{
    WifiSsid,
    WifiPassword,
    HubHost,
    HubPort,
    AccountName,
    AccountPassword,
};

// Les champs hors de leurs bornes, dans l'ordre de la page (US-FW-022 CA-7) ; aucun : la configuration est valide.
// « Sans espace » refuse l'octet 0x20 seul : une tabulation ou un caractère de contrôle passe (décision #232).
inline std::vector<ConfigurationField> InvalidFields(const BuzzerConfiguration &configuration)
{
    // Longueur en octets, bornes incluses : aucune normalisation (ni espace retiré, ni casse changée).
    const auto hasLengthBetween = [](const std::string &value, size_t minimum, size_t maximum)
    { return value.size() >= minimum && value.size() <= maximum; };
    std::vector<ConfigurationField> invalidFields;
    if (!hasLengthBetween(configuration.wifiSsid, 1, 32))
        invalidFields.push_back(ConfigurationField::WifiSsid);
    if (!hasLengthBetween(configuration.wifiPassword, 8, 63))
        invalidFields.push_back(ConfigurationField::WifiPassword);
    if (!hasLengthBetween(configuration.hubHost, 1, 253) || configuration.hubHost.find(' ') != std::string::npos)
        invalidFields.push_back(ConfigurationField::HubHost);
    if (configuration.hubPort < 1 || configuration.hubPort > 65535)
        invalidFields.push_back(ConfigurationField::HubPort);
    if (!hasLengthBetween(configuration.accountName, 1, 64))
        invalidFields.push_back(ConfigurationField::AccountName);
    if (!hasLengthBetween(configuration.accountPassword, 12, 72))
        invalidFields.push_back(ConfigurationField::AccountPassword);
    return invalidFields;
}

#endif
