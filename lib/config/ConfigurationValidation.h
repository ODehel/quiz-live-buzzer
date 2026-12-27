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
    AccountName,
    AccountPassword,
    HubFingerprint,
};

// Le nom d'un champ dans le JSON : le bloc enregistré (US-FW-022 CA-17) et le contrat Bluetooth (US-FW-024 : `configuration`, `result`).
inline const char *FieldKey(ConfigurationField field)
{
    switch (field)
    {
    case ConfigurationField::WifiSsid:
        return "wifiSsid";
    case ConfigurationField::WifiPassword:
        return "wifiPassword";
    case ConfigurationField::AccountName:
        return "accountName";
    case ConfigurationField::AccountPassword:
        return "accountPassword";
    case ConfigurationField::HubFingerprint:
        return "hubFingerprint";
    }
    return "";
}

// Une longueur en octets, bornes incluses.
struct LengthBounds
{
    size_t minimum;
    size_t maximum;
};

// Les bornes de CA-7 : un seul endroit.
namespace ConfigurationBounds
{
    constexpr LengthBounds WifiSsid{1, 32};
    constexpr LengthBounds WifiPassword{8, 63};
    constexpr LengthBounds AccountName{1, 64};
    constexpr LengthBounds AccountPassword{12, 72};
}

// Longueur en octets, bornes incluses : aucune normalisation (ni espace retiré, ni casse changée).
inline bool HasLengthWithin(const std::string &value, const LengthBounds &bounds)
{
    return value.size() >= bounds.minimum && value.size() <= bounds.maximum;
}

// Le nom et le mot de passe du compte sont tous deux dans leurs bornes (CA-7) : un compte enregistré, pour US-FW-024 (CA-3, CA-5).
inline bool HasValidAccount(const BuzzerConfiguration &configuration)
{
    return HasLengthWithin(configuration.accountName, ConfigurationBounds::AccountName) &&
           HasLengthWithin(configuration.accountPassword, ConfigurationBounds::AccountPassword);
}

// Les champs hors de leurs bornes, dans l'ordre de US-FW-024 CA-5 (US-FW-022 CA-7) ; aucun : la configuration est valide.
inline std::vector<ConfigurationField> InvalidFields(const BuzzerConfiguration &configuration)
{
    std::vector<ConfigurationField> invalidFields;
    if (!HasLengthWithin(configuration.wifiSsid, ConfigurationBounds::WifiSsid))
        invalidFields.push_back(ConfigurationField::WifiSsid);
    if (!HasLengthWithin(configuration.wifiPassword, ConfigurationBounds::WifiPassword))
        invalidFields.push_back(ConfigurationField::WifiPassword);
    if (!HasLengthWithin(configuration.accountName, ConfigurationBounds::AccountName))
        invalidFields.push_back(ConfigurationField::AccountName);
    if (!HasLengthWithin(configuration.accountPassword, ConfigurationBounds::AccountPassword))
        invalidFields.push_back(ConfigurationField::AccountPassword);
    return invalidFields;
}

#endif
