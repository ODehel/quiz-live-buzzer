#ifndef WIFI_ACCESS_POINT_H
#define WIFI_ACCESS_POINT_H

#include "AccessPoint.h"

// Le point d'accès WPA2 d'Arduino, à l'adresse 192.168.4.1 (US-FW-022 CA-12). Le Wi-Fi est déjà en mode point d'accès seul (`main.cpp`) : la station est coupée.
class WiFiAccessPoint : public AccessPoint
{
public:
    void Open(const std::string &name, const std::string &password) override;
};

#endif
