#include <WiFi.h>
#include "ArduinoWifiStation.h"

void ArduinoWifiStation::Begin(const std::string &ssid, const std::string &password)
{
    WiFi.begin(ssid.c_str(), password.c_str());
}

bool ArduinoWifiStation::IsConnected()
{
    return WiFi.status() == WL_CONNECTED;
}
