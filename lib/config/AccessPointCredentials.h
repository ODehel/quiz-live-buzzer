#ifndef ACCESS_POINT_CREDENTIALS_H
#define ACCESS_POINT_CREDENTIALS_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include "RandomSource.h"

// L'adresse MAC du point d'accès du buzzer, six octets dans l'ordre où elle s'écrit.
using MacAddress = std::array<uint8_t, 6>;

// Le nom du point d'accès (US-FW-022 CA-12) : « BuzzOLive- » et les 4 derniers chiffres hexadécimaux de la MAC, en majuscules.
inline std::string AccessPointName(const MacAddress &mac)
{
    constexpr const char *HexadecimalDigits = "0123456789ABCDEF";
    std::string name = "BuzzOLive-";
    for (size_t index = 4; index < mac.size(); ++index)
    {
        name += HexadecimalDigits[mac[index] >> 4];
        name += HexadecimalDigits[mac[index] & 0x0F];
    }
    return name;
}

inline std::string AccessPointPassword(RandomSource &random)
{
    return "";
}

#endif
