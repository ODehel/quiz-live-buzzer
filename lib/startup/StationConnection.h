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

    // L'intervalle entre deux lectures de l'état du Wi-Fi.
    static constexpr unsigned long PollMilliseconds = 100;

public:
    StationConnection(WifiStation &wifi, Clock &clock, Sleeper &sleeper) : wifi(wifi), clock(clock), sleeper(sleeper)
    {
    }

    bool Connect(const std::string &ssid, const std::string &password)
    {
        wifi.Begin(ssid, password);
        while (!wifi.IsConnected())
            sleeper.Sleep(PollMilliseconds);
        return true;
    }
};

#endif
