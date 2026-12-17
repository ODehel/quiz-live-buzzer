#ifndef ACCESS_POINT_CREDENTIALS_H
#define ACCESS_POINT_CREDENTIALS_H

#include <array>
#include <cstdint>
#include <string>

// L'adresse MAC du point d'accès du buzzer, six octets dans l'ordre où elle s'écrit.
using MacAddress = std::array<uint8_t, 6>;

inline std::string AccessPointName(const MacAddress &mac)
{
    return "";
}

#endif
