#ifndef CONFIGURATION_STORE_H
#define CONFIGURATION_STORE_H

#include <ArduinoJson.h>
#include <optional>
#include <string>
#include "BuzzerConfiguration.h"
#include "ConfigurationStorage.h"
#include "ConfigurationValidation.h"

// Les clés du bloc JSON enregistré : un seul endroit pour l'écriture et la lecture.
namespace ConfigurationKeys
{
constexpr const char *WifiSsid = "wifiSsid";
constexpr const char *WifiPassword = "wifiPassword";
constexpr const char *HubHost = "hubHost";
constexpr const char *HubPort = "hubPort";
constexpr const char *AccountName = "accountName";
constexpr const char *AccountPassword = "accountPassword";
}

// Lit et enregistre la configuration du buzzer dans son stockage (US-FW-022 CA-8, CA-17).
class ConfigurationStore
{
private:
    ConfigurationStorage &storage;

public:
    explicit ConfigurationStore(ConfigurationStorage &storage) : storage(storage)
    {
    }

    // Absente, illisible ou invalide (CA-7) : sans valeur. Un champ manquant ou d'un autre type est lu vide (0 pour le port), donc invalide.
    // Chaque texte est relu avec sa longueur : un octet 0x00 revient tel quel, sans couper le champ (aucune normalisation).
    std::optional<BuzzerConfiguration> Load()
    {
        JsonDocument document;
        if (deserializeJson(document, storage.Read().value_or("")))
            return std::nullopt;
        const std::string noText;
        const BuzzerConfiguration configuration{document[ConfigurationKeys::WifiSsid] | noText, document[ConfigurationKeys::WifiPassword] | noText,
                                                document[ConfigurationKeys::HubHost] | noText, document[ConfigurationKeys::HubPort] | 0,
                                                document[ConfigurationKeys::AccountName] | noText, document[ConfigurationKeys::AccountPassword] | noText};
        if (!InvalidFields(configuration).empty())
            return std::nullopt;
        return configuration;
    }

    // Les six champs en un seul bloc, écrit d'un coup (CA-17).
    void Save(const BuzzerConfiguration &configuration)
    {
        JsonDocument document;
        document[ConfigurationKeys::WifiSsid] = configuration.wifiSsid;
        document[ConfigurationKeys::WifiPassword] = configuration.wifiPassword;
        document[ConfigurationKeys::HubHost] = configuration.hubHost;
        document[ConfigurationKeys::HubPort] = configuration.hubPort;
        document[ConfigurationKeys::AccountName] = configuration.accountName;
        document[ConfigurationKeys::AccountPassword] = configuration.accountPassword;
        std::string block;
        serializeJson(document, block);
        storage.Write(block);
    }
};

#endif
