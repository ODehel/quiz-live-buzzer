#ifndef CONFIGURATION_MODE_ENTRY_H
#define CONFIGURATION_MODE_ENTRY_H

#include <string>
#include "AccessPoint.h"
#include "AccessPointCredentials.h"
#include "ConfigurationScreenDisplay.h"
#include "RandomSource.h"

// L'entrée en mode configuration (US-FW-022 CA-12) : le point d'accès WPA2 `BuzzOLive-XXXX`, un mot de passe tiré à chaque entrée et jamais enregistré,
// puis D6 avec le QR qui le rejoint. D6 reste sans limite de temps : seuls la page (CA-16) ou l'extinction en sortent.
class ConfigurationModeEntry
{
private:
    AccessPoint &accessPoint;
    RandomSource &random;
    ConfigurationScreenDisplay &configurationScreenDisplay;

public:
    ConfigurationModeEntry(AccessPoint &accessPoint, RandomSource &random, ConfigurationScreenDisplay &configurationScreenDisplay)
        : accessPoint(accessPoint), random(random), configurationScreenDisplay(configurationScreenDisplay)
    {
    }

    void Enter(const MacAddress &mac)
    {
        const std::string name = AccessPointName(mac);
        const std::string password = AccessPointPassword(random);
        accessPoint.Open(name, password);
        configurationScreenDisplay.Show(AccessPointQrText(name, password));
    }
};

#endif
