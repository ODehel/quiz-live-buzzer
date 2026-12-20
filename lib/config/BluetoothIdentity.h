#ifndef BLUETOOTH_IDENTITY_H
#define BLUETOOTH_IDENTITY_H

#include <ArduinoJson.h>
#include <optional>
#include <string>
#include "BuzzerConfiguration.h"

// La valeur de la caractéristique `identity`, lue par Angular (US-FW-024 CA-3).
inline std::string BluetoothIdentity(const std::optional<BuzzerConfiguration> &saved)
{
    JsonDocument document;
    if (saved)
        document["account"] = saved->accountName;
    else
        document["account"] = nullptr;
    std::string identity;
    serializeJson(document, identity);
    return identity;
}

#endif
