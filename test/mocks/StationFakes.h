#ifndef STATION_FAKES_H
#define STATION_FAKES_H

#include <optional>
#include <string>
#include <vector>
#include "LoginFakes.h"
#include "Screen.h"
#include "ScreenModel.h"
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

// Le Wi-Fi station, connecté à partir de l'instant `connectsAt`, puis coupé de `dropsAt` à `returnsAt`, sur l'horloge du test.
class FakeWifiStation : public WifiStation
{
private:
    FakeClock &clock;

public:
    unsigned long connectsAt;
    std::optional<unsigned long> dropsAt;
    unsigned long returnsAt = 0;
    std::optional<std::string> begunSsid;
    std::optional<std::string> begunPassword;
    // Les instants des `Begin`, dans l'ordre.
    std::vector<unsigned long> begunAt;

    FakeWifiStation(FakeClock &clock, unsigned long connectsAt) : clock(clock), connectsAt(connectsAt)
    {
    }

    void Begin(const std::string &ssid, const std::string &password) override
    {
        begunSsid = ssid;
        begunPassword = password;
        begunAt.push_back(clock.NowMilliseconds());
    }

    bool IsConnected() override
    {
        const unsigned long now = clock.NowMilliseconds();
        const bool isDropped = dropsAt && now >= *dropsAt && now < returnsAt;
        return now >= connectsAt && !isDropped;
    }
};

// Les écrans affichés, chacun avec son instant sur l'horloge du test.
struct ShownScreen
{
    unsigned long at;
    ScreenModel model;

    bool operator==(const ShownScreen &other) const
    {
        return at == other.at && model == other.model;
    }
};

class TimedScreen : public Screen
{
private:
    FakeClock &clock;

public:
    std::vector<ShownScreen> shown;

    explicit TimedScreen(FakeClock &clock) : clock(clock)
    {
    }

    void Display(const TopBar &, const ScreenModel &screenModel) override
    {
        shown.push_back({clock.NowMilliseconds(), screenModel});
    }
};

#endif
