#ifndef BLUETOOTH_CONFIGURATION_H
#define BLUETOOTH_CONFIGURATION_H

#include <ArduinoJson.h>
#include <optional>
#include <string>
#include "BluetoothResultNotifier.h"
#include "BuzzerConfiguration.h"
#include "Clock.h"
#include "ConfigurationMailbox.h"
#include "ConfigurationStore.h"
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

    void Handle(const std::string &written)
    {
        JsonDocument document;
        deserializeJson(document, written);
        const std::string noText;
        // Ce que le Bluetooth ne porte pas (l'hôte et le port du hub, le compte s'il n'est pas écrit) reste tel qu'enregistré.
        BuzzerConfiguration configuration = store.LoadAsSaved().value_or(BuzzerConfiguration{});
        configuration.wifiSsid = document["wifiSsid"] | noText;
        configuration.wifiPassword = document["wifiPassword"] | noText;
        if (!document["accountName"].isNull())
        {
            configuration.accountName = document["accountName"] | noText;
            configuration.accountPassword = document["accountPassword"] | noText;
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
