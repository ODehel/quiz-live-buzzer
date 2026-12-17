#ifndef BUZZER_CONFIGURATION_H
#define BUZZER_CONFIGURATION_H

#include <string>

// La configuration saisie dans la page du buzzer (US-FW-022 CA-7) : le Wi-Fi, l'adresse du hub et le compte du buzzer, sans normalisation.
struct BuzzerConfiguration
{
    std::string wifiSsid;
    std::string wifiPassword;
    std::string hubHost;
    int hubPort{};
    std::string accountName;
    std::string accountPassword;
};

#endif
