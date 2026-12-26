#ifndef ACCESS_POINT_CREDENTIALS_H
#define ACCESS_POINT_CREDENTIALS_H

#include <cstddef>
#include <cstdint>
#include <string>
#include "BuzzerName.h"
#include "RandomSource.h"

// Le nom du point d'accès (US-FW-022 CA-12) : celui du buzzer.
inline std::string AccessPointName(const MacAddress &mac)
{
    return BuzzerName(mac);
}

// Le mot de passe du point d'accès, tiré à chaque entrée en mode configuration (US-FW-022 CA-12) : 12 caractères parmi « a-z » et « 2-9 »,
// sans « ; », « , », « : », « \ » ni « " » : rien à échapper dans la chaîne `WIFI:`. Le reste de la division (2³² n'est pas un multiple de 34) biaise chaque caractère de moins de 10⁻⁸ : négligeable.
inline std::string AccessPointPassword(RandomSource &random)
{
    constexpr size_t Length = 12;
    const std::string alphabet = "abcdefghijklmnopqrstuvwxyz23456789";
    std::string password;
    for (size_t index = 0; index < Length; ++index)
        password += alphabet[random.Next() % alphabet.size()];
    return password;
}

// La chaîne du QR de D6 (US-FW-022 CA-12) : rejoindre le point d'accès WPA2 par son nom et son mot de passe. Ni le nom ni le mot de passe n'ont de caractère à échapper.
inline std::string AccessPointQrText(const std::string &name, const std::string &password)
{
    return "WIFI:T:WPA;S:" + name + ";P:" + password + ";;";
}

#endif
