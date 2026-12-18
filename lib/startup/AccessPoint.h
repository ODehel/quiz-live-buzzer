#ifndef ACCESS_POINT_H
#define ACCESS_POINT_H

#include <string>

// Le point d'accès WPA2 du buzzer en mode configuration (`WiFi.softAP` en production, adresse 192.168.4.1) : US-FW-022 CA-12.
class AccessPoint
{
public:
    virtual ~AccessPoint() = default;
    virtual void Open(const std::string &name, const std::string &password) = 0;
};

#endif
