#ifndef CONFIGURATION_MODE_ENTRY_H
#define CONFIGURATION_MODE_ENTRY_H

#include "AccessPoint.h"
#include "AccessPointCredentials.h"
#include "ConfigurationScreenDisplay.h"
#include "RandomSource.h"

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
        accessPoint.Open(AccessPointName(mac), AccessPointPassword(random));
    }
};

#endif
