#ifndef BLUETOOTH_CONFIGURATION_H
#define BLUETOOTH_CONFIGURATION_H

#include <ArduinoJson.h>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#include "BluetoothResultNotifier.h"
#include "BuzzerConfiguration.h"
#include "Clock.h"
#include "ConfigurationMailbox.h"
#include "ConfigurationStore.h"
#include "ConfigurationValidation.h"
#include "ConfigurationWrite.h"
#include "DelayedRestart.h"
#include "PairingPoller.h"
#include "Restarter.h"

// L'écriture `configuration` reçue par Bluetooth, traitée dans la tâche principale (US-FW-024 CA-11) : enregistrée en un bloc si elle est valide,
// le résultat notifié, puis le redémarrage 2 s après (CA-4 à CA-7). La lecture de l'écriture est celle de `ConfigurationWrite`.
class BluetoothConfiguration : public PairingPoller
{
private:
    ConfigurationMailbox &mailbox;
    ConfigurationStore &store;
    BluetoothResultNotifier &notifier;
    DelayedRestart restart;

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

    // Une écriture invalide n'enregistre rien et ne touche pas au redémarrage déjà prévu (CA-5, CA-7).
    void Handle(const std::string &written)
    {
        const ConfigurationWrite::Reading reading = ConfigurationWrite::Read(written, store.LoadAsSaved());
        if (const auto *invalidFields = std::get_if<std::vector<ConfigurationField>>(&reading))
        {
            NotifyInvalid(*invalidFields);
            return;
        }
        store.Save(std::get<BuzzerConfiguration>(reading));
        notifier.Notify(R"({"saved":true})");
        restart.Schedule();
    }

public:
    BluetoothConfiguration(ConfigurationMailbox &mailbox, ConfigurationStore &store, BluetoothResultNotifier &notifier, Clock &clock, Restarter &restarter)
        : mailbox(mailbox), store(store), notifier(notifier), restart(clock, restarter)
    {
    }

    // Appelé à chaque tour de la tâche principale : traite l'écriture déposée, puis redémarre quand le délai est écoulé.
    void Poll() override
    {
        const std::optional<std::string> written = mailbox.Take();
        if (written)
            Handle(*written);
        restart.Poll();
    }
};

#endif
