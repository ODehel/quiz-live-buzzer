#ifndef CONFIGURATION_WRITE_H
#define CONFIGURATION_WRITE_H

#include <ArduinoJson.h>
#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#include "BuzzerConfiguration.h"
#include "ConfigurationValidation.h"

// La lecture de l'écriture `configuration` du contrat Bluetooth (US-FW-024 CA-4 à CA-6) : la configuration à enregistrer,
// ou les champs fautifs dans l'ordre wifiSsid, wifiPassword, accountName, accountPassword (CA-5).
class ConfigurationWrite
{
private:
    // La taille d'une écriture, au plus, en octets (CA-5) : la taille maximale d'un attribut Bluetooth.
    static constexpr size_t MaxBytes = 512;

    // Les champs fautifs parmi les quatre que porte le Bluetooth, dans l'ordre de CA-5 ; l'hôte et le port du hub n'en sont pas (décision #239).
    static std::vector<ConfigurationField> WrittenFieldsOutOfTheirBounds(const BuzzerConfiguration &configuration)
    {
        std::vector<ConfigurationField> invalidFields;
        for (const ConfigurationField field : InvalidFields(configuration))
            if (field != ConfigurationField::HubHost && field != ConfigurationField::HubPort)
                invalidFields.push_back(field);
        return invalidFields;
    }

    // Les deux champs du compte, à la fin de la liste (CA-5 : leur ordre suit ceux du Wi-Fi), chacun une fois.
    static void MarkTheWholeAccountInvalid(std::vector<ConfigurationField> &invalidFields)
    {
        invalidFields.erase(std::remove_if(invalidFields.begin(), invalidFields.end(), [](ConfigurationField field)
                                           { return field == ConfigurationField::AccountName || field == ConfigurationField::AccountPassword; }),
                            invalidFields.end());
        invalidFields.push_back(ConfigurationField::AccountName);
        invalidFields.push_back(ConfigurationField::AccountPassword);
    }

public:
    using Reading = std::variant<BuzzerConfiguration, std::vector<ConfigurationField>>;

    // `saved` : la configuration telle qu'enregistrée (`ConfigurationStore::LoadAsSaved`). Ce que le Bluetooth ne porte pas (l'hôte et le port du hub,
    // le compte s'il n'est pas écrit) en est repris ; sans elle, vide. Un champ à null n'est pas écrit ; un champ d'un autre type qu'un texte est lu vide.
    static Reading Read(const std::string &written, const std::optional<BuzzerConfiguration> &saved)
    {
        JsonDocument document;
        if (written.size() > MaxBytes || deserializeJson(document, written) || !document.is<JsonObject>())
            return std::vector<ConfigurationField>{ConfigurationField::WifiSsid, ConfigurationField::WifiPassword, ConfigurationField::AccountName,
                                                   ConfigurationField::AccountPassword};
        const std::string noText;
        BuzzerConfiguration configuration = saved.value_or(BuzzerConfiguration{});
        configuration.wifiSsid = document[FieldKey(ConfigurationField::WifiSsid)] | noText;
        configuration.wifiPassword = document[FieldKey(ConfigurationField::WifiPassword)] | noText;
        const bool isNameWritten = !document[FieldKey(ConfigurationField::AccountName)].isNull();
        const bool isPasswordWritten = !document[FieldKey(ConfigurationField::AccountPassword)].isNull();
        const bool isAccountWritten = isNameWritten && isPasswordWritten;
        if (isAccountWritten)
        {
            configuration.accountName = document[FieldKey(ConfigurationField::AccountName)] | noText;
            configuration.accountPassword = document[FieldKey(ConfigurationField::AccountPassword)] | noText;
        }
        std::vector<ConfigurationField> invalidFields = WrittenFieldsOutOfTheirBounds(configuration);
        // Sans compte entier écrit, le compte enregistré n'est gardé que s'il est valide ; un seul de ses deux champs écrit ne compte pas.
        if (!isAccountWritten && (isNameWritten || isPasswordWritten || !HasValidAccount(configuration)))
            MarkTheWholeAccountInvalid(invalidFields);
        if (!invalidFields.empty())
            return invalidFields;
        return configuration;
    }
};

#endif
