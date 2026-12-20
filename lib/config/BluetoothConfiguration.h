#ifndef BLUETOOTH_CONFIGURATION_H
#define BLUETOOTH_CONFIGURATION_H

#include <ArduinoJson.h>
#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>
#include "BluetoothResultNotifier.h"
#include "BuzzerConfiguration.h"
#include "Clock.h"
#include "ConfigurationMailbox.h"
#include "ConfigurationStore.h"
#include "ConfigurationValidation.h"
#include "DelayedRestart.h"
#include "Restarter.h"

// L'écriture `configuration` reçue par Bluetooth (US-FW-024 CA-4 à CA-7), traitée dans la tâche principale (CA-11).
class BluetoothConfiguration
{
private:
    ConfigurationMailbox &mailbox;
    ConfigurationStore &store;
    BluetoothResultNotifier &notifier;
    DelayedRestart restart;

    // La taille d'une écriture, au plus, en octets (CA-5) : la taille maximale d'un attribut Bluetooth.
    static constexpr size_t MaxWriteBytes = 512;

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

    void NotifyInvalid(const std::vector<ConfigurationField> &invalidFields)
    {
        JsonDocument document;
        const JsonArray invalid = document["invalid"].to<JsonArray>();
        for (const ConfigurationField field : invalidFields)
            invalid.add(FieldKey(field));
        std::string result;
        serializeJson(document, result);
        notifier.Notify(result);
    }

    void Handle(const std::string &written)
    {
        JsonDocument document;
        if (written.size() > MaxWriteBytes || deserializeJson(document, written) || !document.is<JsonObject>())
        {
            NotifyInvalid({ConfigurationField::WifiSsid, ConfigurationField::WifiPassword, ConfigurationField::AccountName, ConfigurationField::AccountPassword});
            return;
        }
        const std::string noText;
        // Ce que le Bluetooth ne porte pas (l'hôte et le port du hub, le compte s'il n'est pas écrit) reste tel qu'enregistré.
        BuzzerConfiguration configuration = store.LoadAsSaved().value_or(BuzzerConfiguration{});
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
        {
            NotifyInvalid(invalidFields);
            return;
        }
        store.Save(configuration);
        notifier.Notify(R"({"saved":true})");
        restart.Schedule();
    }

public:
    BluetoothConfiguration(ConfigurationMailbox &mailbox, ConfigurationStore &store, BluetoothResultNotifier &notifier, Clock &clock, Restarter &restarter)
        : mailbox(mailbox), store(store), notifier(notifier), restart(clock, restarter)
    {
    }

    // Appelé à chaque tour de la tâche principale : traite l'écriture déposée, puis redémarre quand le délai est écoulé.
    void Poll()
    {
        const std::optional<std::string> written = mailbox.Take();
        if (written)
            Handle(*written);
        restart.Poll();
    }
};

#endif
