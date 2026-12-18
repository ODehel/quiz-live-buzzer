#ifndef WIFI_STATION_H
#define WIFI_STATION_H

#include <string>

// Le Wi-Fi du buzzer en station (`WiFi.begin`, `WiFi.status()` en production) : US-FW-022 CA-11.
class WifiStation
{
public:
    virtual ~WifiStation() = default;
    virtual void Begin(const std::string &ssid, const std::string &password) = 0;
    virtual bool IsConnected() = 0;
};

#endif
