#ifndef CONFIGURATION_VALIDATION_H
#define CONFIGURATION_VALIDATION_H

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

// Les champs hors de leurs bornes (US-FW-022 CA-7) ; aucun : la configuration est valide.
inline std::vector<ConfigurationField> InvalidFields(const BuzzerConfiguration &configuration)
{
    std::vector<ConfigurationField> invalidFields;
    if (configuration.wifiSsid.empty() || configuration.wifiSsid.size() > 32)
        invalidFields.push_back(ConfigurationField::WifiSsid);
    if (configuration.wifiPassword.size() < 8 || configuration.wifiPassword.size() > 63)
        invalidFields.push_back(ConfigurationField::WifiPassword);
    if (configuration.hubHost.empty() || configuration.hubHost.size() > 253 || configuration.hubHost.find(' ') != std::string::npos)
        invalidFields.push_back(ConfigurationField::HubHost);
    if (configuration.hubPort < 1 || configuration.hubPort > 65535)
        invalidFields.push_back(ConfigurationField::HubPort);
    if (configuration.accountName.empty() || configuration.accountName.size() > 64)
        invalidFields.push_back(ConfigurationField::AccountName);
    if (configuration.accountPassword.size() < 12 || configuration.accountPassword.size() > 72)
        invalidFields.push_back(ConfigurationField::AccountPassword);
    return invalidFields;
}

#endif
