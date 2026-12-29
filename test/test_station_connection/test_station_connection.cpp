#include <gtest/gtest.h>

#include <string>
#include <vector>
#include "../mocks/LoginFakes.h"
#include "../mocks/StationFakes.h"
#include "InitScreenDisplay.h"
#include "PairingScreenDisplay.h"
#include "ScreenPresenter.h"
#include "StationConnection.h"
#include "TokenAcquisition.h"

// Un login qui n'aboutit que si le Wi-Fi est là, et qui note l'instant de chaque essai.
class WifiDependentTokenFetcher : public TokenFetcher
{
private:
    FakeClock &clock;
    WifiStation &wifi;

public:
    std::vector<unsigned long> attemptedAt;

    WifiDependentTokenFetcher(FakeClock &clock, WifiStation &wifi) : clock(clock), wifi(wifi)
    {
    }

    LoginResult Fetch() override
    {
        attemptedAt.push_back(clock.NowMilliseconds());
        return wifi.IsConnected() ? LoginResult{LoginStatus::Success, "any-token"} : LoginResult{LoginStatus::Failed, ""};
    }
};

class StationConnectionTest : public ::testing::Test
{
protected:
    FakeClock clock;
    ClockAdvancingSleeper sleeper{clock};
    FakeWifiStation wifi{clock, 0};
    TimedScreen screen{clock};
    const std::string buzzerName = "BuzzOLive-7A3F";
    InitScreenDisplay initScreenDisplay{screen};
    PairingScreenDisplay pairingScreenDisplay{screen, buzzerName};
    StationConnection stationConnection{wifi, initScreenDisplay, pairingScreenDisplay, clock, sleeper};

    ShownScreen PairingAt(unsigned long at) const
    {
        return {at, ScreenPresenter{}.ScreenForPairing(buzzerName)};
    }

    static ShownScreen InitAt(unsigned long at)
    {
        return {at, ScreenPresenter{}.ScreenForInit()};
    }
};

TEST_F(StationConnectionTest, JoinsTheSavedWifi)
{
    stationConnection.Join("Maison", "wifi-secret");

    EXPECT_EQ(wifi.begunSsid, "Maison");
    EXPECT_EQ(wifi.begunPassword, "wifi-secret");
}

// US-FW-024 CA-8 : rejoint avant 30 s, l'écran d'init, déjà affiché, reste.
TEST_F(StationConnectionTest, LeavesTheInitScreenWhenTheWifiJoinsBeforeThirtySeconds)
{
    wifi.connectsAt = 29900;

    stationConnection.Join("Maison", "wifi-secret");

    EXPECT_EQ(clock.NowMilliseconds(), 29900u);
    EXPECT_TRUE(screen.shown.empty());
}

// US-FW-024 CA-8 et CA-9 : l'écran d'appairage à 30 s, une seule fois ; l'écran d'init revient dès que le Wi-Fi est rejoint, aussi tard que ce soit (US-FW-022 CA-11).
TEST_F(StationConnectionTest, ShowsThePairingScreenAtThirtySecondsThenTheInitScreenOnceTheWifiJoins)
{
    wifi.connectsAt = 600000;

    stationConnection.Join("Maison", "wifi-secret");

    EXPECT_EQ(screen.shown, (std::vector<ShownScreen>{PairingAt(30000), InitAt(600000)}));
}

// US-FW-022 CA-11 : réessayé sans fin. Le framework relance seul la plupart des échecs, pas tous (mot de passe refusé) : la connexion est relancée toutes les 30 s.
TEST_F(StationConnectionTest, BeginsTheWifiAgainEveryThirtySeconds)
{
    wifi.connectsAt = 89900;

    stationConnection.Join("Maison", "wifi-secret");

    EXPECT_EQ(wifi.begunAt, (std::vector<unsigned long>{0, 30000, 60000}));
    EXPECT_EQ(wifi.begunSsid, "Maison");
    EXPECT_EQ(wifi.begunPassword, "wifi-secret");
}

// US-FW-023 CA-7 : un Wi-Fi rejoint puis perdu pendant la recherche du hub ; le framework le rejoint seul, sans nouvelle demande avant 30 s.
TEST_F(StationConnectionTest, WaitsForALostWifiWithoutLeavingTheInitScreenBeforeThirtySeconds)
{
    stationConnection.Join("Maison", "wifi-secret");
    clock.SetNow(5000);
    wifi.connectsAt = 34900;

    stationConnection.WaitUntilConnected();

    EXPECT_EQ(clock.NowMilliseconds(), 34900u);
    EXPECT_TRUE(screen.shown.empty());
    EXPECT_EQ(wifi.begunAt.size(), 1u);
}

TEST_F(StationConnectionTest, ShowsThePairingScreenOnceTheWifiIsLostForThirtySeconds)
{
    stationConnection.Join("Maison", "wifi-secret");
    clock.SetNow(5000);
    wifi.connectsAt = 40000;

    stationConnection.WaitUntilConnected();

    EXPECT_EQ(screen.shown, (std::vector<ShownScreen>{PairingAt(35000), InitAt(40000)}));
}

// Le Wi-Fi perdu pendant les réessais du login (dette « Wi-Fi perdu pendant les réessais ») : aucun essai pendant la coupure, le Wi-Fi est relancé, et le login reprend à son retour.
TEST_F(StationConnectionTest, KeepsTheLoginWaitingForAWifiLostDuringItsRetries)
{
    stationConnection.Join("Maison", "wifi-secret");
    wifi.dropsAt = 1000;
    wifi.returnsAt = 40000;
    WifiDependentTokenFetcher tokenFetcher{clock, wifi};
    TokenAcquisition tokenAcquisition{tokenFetcher, stationConnection, sleeper, 5000};
    clock.Advance(1000);

    const LoginResult result = tokenAcquisition.Acquire();

    EXPECT_EQ("any-token", result.token);
    EXPECT_EQ(tokenFetcher.attemptedAt, (std::vector<unsigned long>{40000}));
    EXPECT_EQ(wifi.begunAt, (std::vector<unsigned long>{0, 31000}));
    EXPECT_EQ(screen.shown, (std::vector<ShownScreen>{PairingAt(31000), InitAt(40000)}));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
