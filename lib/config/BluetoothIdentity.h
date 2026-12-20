#ifndef BLUETOOTH_IDENTITY_H
#define BLUETOOTH_IDENTITY_H

#include <optional>
#include <string>
#include "BuzzerConfiguration.h"

// La valeur de la caractéristique `identity`, lue par Angular (US-FW-024 CA-3).
inline std::string BluetoothIdentity(const std::optional<BuzzerConfiguration> &)
{
    return R"({"account":null})";
}

#endif
