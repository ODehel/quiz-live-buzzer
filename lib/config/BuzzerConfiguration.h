#ifndef BUZZER_CONFIGURATION_H
#define BUZZER_CONFIGURATION_H

#include <string>
#include "CharacterModel.h"

// La configuration du buzzer (US-FW-022 CA-7) : le Wi-Fi, le compte et l'empreinte SHA-256 du certificat du hub (US-FW-025 CA-4), sans normalisation.
// L'adresse du hub se cherche sur le réseau (US-FW-023).
struct BuzzerConfiguration
{
    std::string wifiSsid;
    std::string wifiPassword;
    std::string accountName;
    std::string accountPassword;
    std::string hubFingerprint;
    // Le personnage des réactions, masculin tant que l'appairage ne l'a pas réglé (US-FW-014 CA-9).
    CharacterModel character = CharacterModel::Male;
};

#endif
