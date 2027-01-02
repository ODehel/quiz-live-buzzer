#ifndef CONFIGURATION_VALIDATION_H
#define CONFIGURATION_VALIDATION_H

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <string>
#include <vector>
#include "BuzzerConfiguration.h"

// Dans l'ordre de US-FW-024 CA-5, puis `hubFingerprint` (US-FW-025 CA-6) et `character` (US-FW-014 CA-9) : `ConfigurationWrite` trie les champs fautifs avec lui.
enum class ConfigurationField
{
    WifiSsid,
    WifiPassword,
    AccountName,
    AccountPassword,
    HubFingerprint,
    Character,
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
    case ConfigurationField::Character:
        return "character";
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

// Le SHA-256 du certificat du hub : 64 chiffres hexadécimaux exactement, en minuscules ou en majuscules (US-FW-025 CA-4).
inline bool IsSha256Fingerprint(const std::string &value)
{
    constexpr size_t digits = 64;
    return value.size() == digits && std::all_of(value.begin(), value.end(), [](unsigned char character)
                                                 { return std::isxdigit(character) != 0; });
}

// Le nom et le mot de passe du compte sont tous deux dans leurs bornes (CA-7) : un compte enregistré, pour US-FW-024 (CA-3, CA-5).
inline bool HasValidAccount(const BuzzerConfiguration &configuration)
{
    return HasLengthWithin(configuration.accountName, ConfigurationBounds::AccountName) &&
           HasLengthWithin(configuration.accountPassword, ConfigurationBounds::AccountPassword);
}

// Les champs hors de leurs bornes (US-FW-022 CA-7, US-FW-025 CA-4), dans l'ordre de `ConfigurationField` ; aucun : la configuration est valide.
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
    if (!IsSha256Fingerprint(configuration.hubFingerprint))
        invalidFields.push_back(ConfigurationField::HubFingerprint);
    return invalidFields;
}

#endif
