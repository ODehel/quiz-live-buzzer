#ifndef STATION_FAKES_H
#define STATION_FAKES_H

#include <optional>
#include <string>
#include "LoginFakes.h"
#include "Sleeper.h"
#include "WifiStation.h"

// Une attente qui fait avancer l'horloge du test d'autant.
class ClockAdvancingSleeper : public Sleeper
{
private:
    FakeClock &clock;

public:
    explicit ClockAdvancingSleeper(FakeClock &clock) : clock(clock)
    {
    }

    void Sleep(unsigned long milliseconds) override
    {
        clock.Advance(milliseconds);
    }
};

// Le Wi-Fi station, connecté à partir de l'instant donné, sur l'horloge du test.
class FakeWifiStation : public WifiStation
{
private:
    FakeClock &clock;

public:
    unsigned long connectsAt;
    std::optional<std::string> begunSsid;
    std::optional<std::string> begunPassword;

    FakeWifiStation(FakeClock &clock, unsigned long connectsAt) : clock(clock), connectsAt(connectsAt)
    {
    }

    void Begin(const std::string &ssid, const std::string &password) override
    {
        begunSsid = ssid;
        begunPassword = password;
    }

    bool IsConnected() override
    {
        return clock.NowMilliseconds() >= connectsAt;
    }
};

#endif
