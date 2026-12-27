#ifndef BUZZER_CONFIGURATION_H
#define BUZZER_CONFIGURATION_H

#include <string>

// La configuration du buzzer (US-FW-022 CA-7) : le Wi-Fi et le compte, sans normalisation. Le hub se cherche sur le réseau (US-FW-023).
struct BuzzerConfiguration
{
    std::string wifiSsid;
    std::string wifiPassword;
    std::string accountName;
    std::string accountPassword;
};

#endif
