#ifndef STATION_CONNECTION_H
#define STATION_CONNECTION_H

#include <string>
#include "Clock.h"
#include "Sleeper.h"
#include "WifiStation.h"

class StationConnection
{
private:
    WifiStation &wifi;
    Clock &clock;
    Sleeper &sleeper;

public:
    StationConnection(WifiStation &wifi, Clock &clock, Sleeper &sleeper) : wifi(wifi), clock(clock), sleeper(sleeper)
    {
    }

    bool Connect(const std::string &ssid, const std::string &password)
    {
        return false;
    }
};

#endif
