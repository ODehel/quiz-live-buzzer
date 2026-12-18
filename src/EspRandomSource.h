#ifndef ESP_RANDOM_SOURCE_H
#define ESP_RANDOM_SOURCE_H

#include "RandomSource.h"

// Le générateur matériel (`esp_random`) : vraiment aléatoire radio allumée, d'où `WiFi.mode(WIFI_AP)` avant le tirage du mot de passe (`main.cpp`, US-FW-022 CA-12).
class EspRandomSource : public RandomSource
{
public:
    uint32_t Next() override;
};

#endif
