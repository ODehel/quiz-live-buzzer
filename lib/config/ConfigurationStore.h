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

    // Absente, illisible ou invalide (CA-7) : sans valeur. Un champ manquant ou d'un autre type est lu vide, donc invalide.
    std::optional<BuzzerConfiguration> Load()
    {
        const std::optional<BuzzerConfiguration> configuration = LoadAsSaved();
        if (!configuration || !InvalidFields(*configuration).empty())
            return std::nullopt;
        return configuration;
    }

    // La configuration enregistrée, même invalide, pour le Bluetooth (US-FW-024 CA-3, CA-4). Absente ou illisible : sans valeur.
    // Un champ manquant ou d'un autre type est lu vide ; une clé inconnue est ignorée, dont `hubHost` et `hubPort` des anciens blocs à six clés (constat 23).
    // Sans personnage enregistré, ou un autre que les deux modèles : masculin, la configuration reste utilisable (US-FW-014 CA-9).
    // Chaque texte est relu avec sa longueur : un octet 0x00 revient tel quel, sans couper le champ (aucune normalisation).
    std::optional<BuzzerConfiguration> LoadAsSaved()
    {
        JsonDocument document;
        if (deserializeJson(document, storage.Read().value_or("")))
            return std::nullopt;
        const std::string noText;
        return BuzzerConfiguration{document[FieldKey(ConfigurationField::WifiSsid)] | noText, document[FieldKey(ConfigurationField::WifiPassword)] | noText,
                                   document[FieldKey(ConfigurationField::AccountName)] | noText, document[FieldKey(ConfigurationField::AccountPassword)] | noText,
                                   document[FieldKey(ConfigurationField::HubFingerprint)] | noText,
                                   CharacterModelNamed(document[FieldKey(ConfigurationField::Character)] | noText).value_or(CharacterModel::Male)};
    }

    // Les six champs en un seul bloc, écrit d'un coup (CA-17).
    void Save(const BuzzerConfiguration &configuration)
    {
        JsonDocument document;
        document[FieldKey(ConfigurationField::WifiSsid)] = configuration.wifiSsid;
        document[FieldKey(ConfigurationField::WifiPassword)] = configuration.wifiPassword;
        document[FieldKey(ConfigurationField::AccountName)] = configuration.accountName;
        document[FieldKey(ConfigurationField::AccountPassword)] = configuration.accountPassword;
        document[FieldKey(ConfigurationField::HubFingerprint)] = configuration.hubFingerprint;
        document[FieldKey(ConfigurationField::Character)] = CharacterModelName(configuration.character);
        std::string block;
        serializeJson(document, block);
        storage.Write(block);
    }
};

#endif
