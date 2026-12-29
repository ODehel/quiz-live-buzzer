#ifndef STATION_CONNECTION_H
#define STATION_CONNECTION_H

#include <string>
#include "Clock.h"
#include "InitScreenDisplay.h"
#include "PairingScreenDisplay.h"
#include "Sleeper.h"
#include "WifiStation.h"
#include "WifiWaiter.h"

// Rejoint le Wi-Fi enregistré, sans fin (US-FW-022 CA-11) ; après 30 s sans connexion, l'écran d'appairage remplace l'écran d'init, qui revient une fois le Wi-Fi rejoint (US-FW-024 CA-8, CA-9).
// Bloquant, comme tout `setup()` (US-FW-005 CA-11). Un mot de passe faux et un réseau absent ne sont pas distingués.
class StationConnection : public WifiWaiter
{
private:
    WifiStation &wifi;
    InitScreenDisplay &initScreenDisplay;
    PairingScreenDisplay &pairingScreenDisplay;
    Clock &clock;
    Sleeper &sleeper;
    std::string ssid;
    std::string password;

    // L'attente avant l'écran d'appairage (US-FW-024 CA-8), et entre deux relances : le framework relance seul la plupart des échecs, mais pas un mot de passe refusé, que la box peut opposer à tort.
    static constexpr unsigned long RetryMilliseconds = 30000;

    // L'intervalle entre deux lectures de l'état du Wi-Fi.
    static constexpr unsigned long PollMilliseconds = 100;

public:
    StationConnection(WifiStation &wifi, InitScreenDisplay &initScreenDisplay, PairingScreenDisplay &pairingScreenDisplay, Clock &clock, Sleeper &sleeper)
        : wifi(wifi), initScreenDisplay(initScreenDisplay), pairingScreenDisplay(pairingScreenDisplay), clock(clock), sleeper(sleeper)
    {
    }

    void Join(const std::string &wifiSsid, const std::string &wifiPassword)
    {
        ssid = wifiSsid;
        password = wifiPassword;
        wifi.Begin(ssid, password);
        WaitUntilConnected();
    }

    // Rend la main tout de suite si le Wi-Fi est là ; perdu depuis `Join`, il est attendu de la même façon (US-FW-023 CA-7).
    void WaitUntilConnected() override
    {
        unsigned long triedAt = clock.NowMilliseconds();
        bool isPairingShown = false;
        while (!wifi.IsConnected())
        {
            if (clock.NowMilliseconds() - triedAt >= RetryMilliseconds)
            {
                if (!isPairingShown)
                    pairingScreenDisplay.Show();
                isPairingShown = true;
                wifi.Begin(ssid, password);
                triedAt = clock.NowMilliseconds();
            }
            sleeper.Sleep(PollMilliseconds);
        }
        if (isPairingShown)
            initScreenDisplay.Show();
    }
};

#endif
