#ifndef BLUETOOTH_IDENTITY_H
#define BLUETOOTH_IDENTITY_H

#include <ArduinoJson.h>
#include <optional>
#include <string>
#include "BuzzerConfiguration.h"
#include "ConfigurationValidation.h"

// La valeur de la caractéristique `identity`, lue par Angular (US-FW-024 CA-3) : le nom du compte enregistré, null sans compte valide (CA-5).
// Jamais de mot de passe ni de Wi-Fi.
inline std::string BluetoothIdentity(const std::optional<BuzzerConfiguration> &saved)
{
    JsonDocument document;
    if (saved && HasValidAccount(*saved))
        document["account"] = saved->accountName;
    else
        document["account"] = nullptr;
    std::string identity;
    serializeJson(document, identity);
    return identity;
}

#endif
