#ifndef ARDUINO_WIFI_STATION_H
#define ARDUINO_WIFI_STATION_H

#include "WifiStation.h"

// Le Wi-Fi station d'Arduino : `WiFi.begin` et `WiFi.status()` (US-FW-022 CA-11).
class ArduinoWifiStation : public WifiStation
{
public:
    void Begin(const std::string &ssid, const std::string &password) override;
    bool IsConnected() override;
};

#endif
