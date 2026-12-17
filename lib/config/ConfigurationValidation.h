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

// Une longueur en octets, bornes incluses.
struct LengthBounds
{
    size_t minimum;
    size_t maximum;
};

// Les bornes de CA-7 : un seul endroit pour la validation et pour les messages de la page (CA-15).
namespace ConfigurationBounds
{
    constexpr LengthBounds WifiSsid{1, 32};
    constexpr LengthBounds WifiPassword{8, 63};
    constexpr LengthBounds HubHost{1, 253};
    constexpr int HubPortMinimum = 1;
    constexpr int HubPortMaximum = 65535;
    constexpr LengthBounds AccountName{1, 64};
    constexpr LengthBounds AccountPassword{12, 72};
}

// Les champs hors de leurs bornes, dans l'ordre de la page (US-FW-022 CA-7) ; aucun : la configuration est valide.
// « Sans espace » refuse l'octet 0x20 seul : une tabulation ou un caractère de contrôle passe (décision #232).
inline std::vector<ConfigurationField> InvalidFields(const BuzzerConfiguration &configuration)
{
    // Longueur en octets, bornes incluses : aucune normalisation (ni espace retiré, ni casse changée).
    const auto hasLengthWithin = [](const std::string &value, const LengthBounds &bounds)
    { return value.size() >= bounds.minimum && value.size() <= bounds.maximum; };
    std::vector<ConfigurationField> invalidFields;
    if (!hasLengthWithin(configuration.wifiSsid, ConfigurationBounds::WifiSsid))
        invalidFields.push_back(ConfigurationField::WifiSsid);
    if (!hasLengthWithin(configuration.wifiPassword, ConfigurationBounds::WifiPassword))
        invalidFields.push_back(ConfigurationField::WifiPassword);
    if (!hasLengthWithin(configuration.hubHost, ConfigurationBounds::HubHost) || configuration.hubHost.find(' ') != std::string::npos)
        invalidFields.push_back(ConfigurationField::HubHost);
    if (configuration.hubPort < ConfigurationBounds::HubPortMinimum || configuration.hubPort > ConfigurationBounds::HubPortMaximum)
        invalidFields.push_back(ConfigurationField::HubPort);
    if (!hasLengthWithin(configuration.accountName, ConfigurationBounds::AccountName))
        invalidFields.push_back(ConfigurationField::AccountName);
    if (!hasLengthWithin(configuration.accountPassword, ConfigurationBounds::AccountPassword))
        invalidFields.push_back(ConfigurationField::AccountPassword);
    return invalidFields;
}

#endif
