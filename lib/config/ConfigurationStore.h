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

    // Les clés du bloc JSON enregistré : un seul endroit pour l'écriture et la lecture.
    struct Keys
    {
        static constexpr const char *WifiSsid = "wifiSsid";
        static constexpr const char *WifiPassword = "wifiPassword";
        static constexpr const char *HubHost = "hubHost";
        static constexpr const char *HubPort = "hubPort";
        static constexpr const char *AccountName = "accountName";
        static constexpr const char *AccountPassword = "accountPassword";
    };

public:
    explicit ConfigurationStore(ConfigurationStorage &storage) : storage(storage)
    {
    }

    // Absente, illisible ou invalide (CA-7) : sans valeur. Un champ manquant ou d'un autre type est lu vide (0 pour le port), donc invalide.
    std::optional<BuzzerConfiguration> Load()
    {
        const std::optional<BuzzerConfiguration> configuration = LoadAsSaved();
        if (!configuration || !InvalidFields(*configuration).empty())
            return std::nullopt;
        return configuration;
    }

    // La configuration enregistrée, même invalide, pour la page (CA-14, CA-15). Absente ou illisible : sans valeur.
    // Un champ manquant ou d'un autre type est lu vide (0 pour le port).
    // Chaque texte est relu avec sa longueur : un octet 0x00 revient tel quel, sans couper le champ (aucune normalisation).
    std::optional<BuzzerConfiguration> LoadAsSaved()
    {
        JsonDocument document;
        if (deserializeJson(document, storage.Read().value_or("")))
            return std::nullopt;
        const std::string noText;
        return BuzzerConfiguration{document[Keys::WifiSsid] | noText, document[Keys::WifiPassword] | noText,
                                   document[Keys::HubHost] | noText, document[Keys::HubPort] | 0,
                                   document[Keys::AccountName] | noText, document[Keys::AccountPassword] | noText};
    }

    // Les six champs en un seul bloc, écrit d'un coup (CA-17).
    void Save(const BuzzerConfiguration &configuration)
    {
        JsonDocument document;
        document[Keys::WifiSsid] = configuration.wifiSsid;
        document[Keys::WifiPassword] = configuration.wifiPassword;
        document[Keys::HubHost] = configuration.hubHost;
        document[Keys::HubPort] = configuration.hubPort;
        document[Keys::AccountName] = configuration.accountName;
        document[Keys::AccountPassword] = configuration.accountPassword;
        std::string block;
        serializeJson(document, block);
        storage.Write(block);
    }
};

#endif
