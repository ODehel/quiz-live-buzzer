#include <WiFi.h>
#include "WiFiAccessPoint.h"

void WiFiAccessPoint::Open(const std::string &name, const std::string &password)
{
    // Un mot de passe de 8 caractères ou plus : `softAP` choisit WPA2 (`WIFI_AUTH_WPA2_PSK`). Même ordre que l'exemple `CaptivePortal` de `DNSServer`.
    const IPAddress address(192, 168, 4, 1);
    WiFi.softAP(name.c_str(), password.c_str());
    WiFi.softAPConfig(address, address, IPAddress(255, 255, 255, 0));
}
