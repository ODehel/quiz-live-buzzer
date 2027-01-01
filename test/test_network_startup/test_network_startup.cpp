#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <vector>
#include "../mocks/ConfigurationFakes.h"
#include "../mocks/DiscoveryFakes.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/StationFakes.h"
#include "ConfigurationStore.h"
#include "HubDiscovery.h"
#include "HubSearch.h"
#include "InitScreenDisplay.h"
#include "NetworkStartup.h"
#include "PairingScreenDisplay.h"
#include "ScreenPresenter.h"
#include "StationConnection.h"

class NetworkStartupTest : public ::testing::Test
{
protected:
    FakeClock clock;
    ClockAdvancingSleeper sleeper{clock};
    FakeConfigurationStorage storage;
    ConfigurationStore store{storage};
    FakeWifiStation wifi{clock, 2000};
    TimedScreen screen{clock};
    const std::string buzzerName = "BuzzOLive-7A3F";
    InitScreenDisplay initScreenDisplay{screen};
    PairingScreenDisplay pairingScreenDisplay{screen, buzzerName};
    StationConnection stationConnection{wifi, initScreenDisplay, pairingScreenDisplay, clock, sleeper};
    FakeDiscoverySocket socket{clock};
    HubSearch hubSearch{socket, clock};
    HubDiscovery hubDiscovery{hubSearch, stationConnection, sleeper};
    NetworkStartup networkStartup{store, stationConnection, hubDiscovery, pairingScreenDisplay};
};

// US-FW-022 CA-8, US-FW-023 CA-6 : le Wi-Fi enregistré, puis le hub qui répond.
TEST_F(NetworkStartupTest, JoinsTheSavedWifiThenFindsTheHub)
{
    store.Save(ValidConfiguration());
    socket.Schedule(2500, HubAnswerText, "192.168.0.12");

    const std::optional<JoinedNetwork> joined = networkStartup.Run();

    ASSERT_TRUE(joined.has_value());
    EXPECT_EQ(joined->configuration, ValidConfiguration());
    EXPECT_EQ(joined->hub.host, "192.168.0.12");
    EXPECT_EQ(joined->hub.port, 3000);
    EXPECT_EQ(wifi.begunSsid, ValidConfiguration().wifiSsid);
    EXPECT_EQ(wifi.begunPassword, ValidConfiguration().wifiPassword);
}

// US-FW-023 CA-1 : rien n'est diffusé avant le Wi-Fi.
TEST_F(NetworkStartupTest, SearchesTheHubOnlyOnceTheWifiIsThere)
{
    store.Save(ValidConfiguration());
    socket.Schedule(2500, HubAnswerText, "192.168.0.12");

    networkStartup.Run();

    EXPECT_EQ(socket.sent, std::vector<SentRequest>{RequestAt(2000)});
}

// US-FW-022 CA-9, US-FW-024 CA-8 : sans configuration, l'écran d'appairage aussitôt, ni Wi-Fi ni recherche.
TEST_F(NetworkStartupTest, ShowsThePairingScreenAloneWithoutConfiguration)
{
    const std::optional<JoinedNetwork> joined = networkStartup.Run();

    EXPECT_FALSE(joined.has_value());
    EXPECT_EQ(screen.shown, (std::vector<ShownScreen>{{0, ScreenPresenter{}.ScreenForPairing(buzzerName)}}));
    EXPECT_FALSE(wifi.begunSsid.has_value());
    EXPECT_EQ(socket.openCount, 0);
}

TEST_F(NetworkStartupTest, ShowsThePairingScreenAloneWithAnInvalidConfiguration)
{
    BuzzerConfiguration invalid = ValidConfiguration();
    invalid.wifiPassword = "short";
    store.Save(invalid);
    socket.Schedule(2500, HubAnswerText, "192.168.0.12");

    EXPECT_FALSE(networkStartup.Run().has_value());

    EXPECT_EQ(screen.shown, (std::vector<ShownScreen>{{0, ScreenPresenter{}.ScreenForPairing(buzzerName)}}));
    EXPECT_FALSE(wifi.begunSsid.has_value());
}

// US-FW-025 CA-9 : un buzzer d'avant l'empreinte (un compte et un Wi-Fi valides) ne rejoint ni le Wi-Fi ni le hub ; l'écran demande de le réappairer.
TEST_F(NetworkStartupTest, ShowsThePairingScreenAloneWithoutAHubFingerprint)
{
    BuzzerConfiguration withoutFingerprint = ValidConfiguration();
    withoutFingerprint.hubFingerprint = "";
    store.Save(withoutFingerprint);
    socket.Schedule(2500, HubAnswerText, "192.168.0.12");

    EXPECT_FALSE(networkStartup.Run().has_value());

    EXPECT_EQ(screen.shown, (std::vector<ShownScreen>{{0, ScreenPresenter{}.ScreenForPairing(buzzerName)}}));
    EXPECT_FALSE(wifi.begunSsid.has_value());
    EXPECT_EQ(socket.openCount, 0);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
