#ifndef STATION_CONNECTION_H
#define STATION_CONNECTION_H

#include <string>
#include "Clock.h"
#include "Sleeper.h"
#include "WifiStation.h"

// Rejoint le Wi-Fi enregistré (US-FW-022 CA-11) : faux s'il n'est pas connecté 30 s après `WiFi.begin`, et le buzzer entre en mode configuration.
// Bloquant, comme tout `setup()` (US-FW-005 CA-11) : l'écran d'init reste pendant l'attente. Un mot de passe faux et un réseau absent ne sont pas distingués.
class StationConnection
{
private:
    WifiStation &wifi;
    Clock &clock;
    Sleeper &sleeper;

    // L'attente du Wi-Fi avant le mode configuration (CA-11). Confirmée par Olivier, non mesurée (US-FW-022 constat 4).
    static constexpr unsigned long TimeoutMilliseconds = 30000;

    // L'intervalle entre deux lectures de l'état du Wi-Fi.
    static constexpr unsigned long PollMilliseconds = 100;

public:
    StationConnection(WifiStation &wifi, Clock &clock, Sleeper &sleeper) : wifi(wifi), clock(clock), sleeper(sleeper)
    {
    }

    bool Connect(const std::string &ssid, const std::string &password)
    {
        const unsigned long begunAt = clock.NowMilliseconds();
        wifi.Begin(ssid, password);
        while (!wifi.IsConnected())
        {
            if (clock.NowMilliseconds() - begunAt >= TimeoutMilliseconds)
                return false;
            sleeper.Sleep(PollMilliseconds);
        }
        return true;
    }
};

#endif
