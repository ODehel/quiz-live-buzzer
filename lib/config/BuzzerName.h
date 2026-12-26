#ifndef BUZZER_NAME_H
#define BUZZER_NAME_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

// Une adresse MAC, six octets dans l'ordre où elle s'écrit.
using MacAddress = std::array<uint8_t, 6>;

// Le nom que le buzzer annonce par Bluetooth et montre sur l'écran d'appairage (US-FW-024 CA-1, CA-8) : « BuzzOLive- » et les 4 derniers chiffres hexadécimaux de sa MAC, en majuscules.
inline std::string BuzzerName(const MacAddress &mac)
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

#endif
