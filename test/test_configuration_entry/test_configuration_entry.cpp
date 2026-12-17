#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <optional>
#include <string>
#include "../mocks/ConfigurationFakes.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/MockGpioPinReader.h"
#include "../mocks/StartupMocks.h"
#include "PowerOnButton.h"
#include "StartupModeSelector.h"
#include "StationConnection.h"

using ::testing::NiceMock;
using ::testing::Return;

class PowerOnButtonTest : public ::testing::Test
{
protected:
    NiceMock<MockGpioPinReader> pin;
    NiceMock<MockSleeper> sleeper;
    PowerOnButton powerOnButton{pin, sleeper};
};

// US-FW-022 CA-10 : le bouton rouge enfoncé à l'allumage, et qui le reste, demande le mode configuration.
TEST_F(PowerOnButtonTest, IsHeldWhenPressedAtPowerOnAndStillPressedAfterTheDebounceWindow)
{
    ON_CALL(pin, Read()).WillByDefault(Return(true));

    EXPECT_TRUE(powerOnButton.IsHeld());
}

// Un rebond de moins de 30 ms (décision #203) : enfoncé à la première lecture, relâché à la seconde, lue après la fenêtre d'anti-rebond.
TEST_F(PowerOnButtonTest, IsNotHeldWhenReleasedWithinTheDebounceWindow)
{
    ::testing::InSequence sequence;
    EXPECT_CALL(pin, Read()).WillOnce(Return(true));
    EXPECT_CALL(sleeper, Sleep(30));
    EXPECT_CALL(pin, Read()).WillOnce(Return(false));

    EXPECT_FALSE(powerOnButton.IsHeld());
}

// Relâché à la première lecture : pas de mode configuration, et le démarrage n'attend pas la fenêtre d'anti-rebond ; la broche n'est pas relue.
TEST_F(PowerOnButtonTest, IsNotHeldAndDoesNotWaitWhenReleasedAtPowerOn)
{
    EXPECT_CALL(pin, Read()).Times(1).WillOnce(Return(false));
    EXPECT_CALL(sleeper, Sleep(::testing::_)).Times(0);

    EXPECT_FALSE(powerOnButton.IsHeld());
}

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

class StationConnectionTest : public ::testing::Test
{
protected:
    FakeClock clock;
    ClockAdvancingSleeper sleeper{clock};
};

// US-FW-022 CA-11 : connecté à 29,9 s, avant la limite de 30 s, le buzzer joue avec le Wi-Fi enregistré.
TEST_F(StationConnectionTest, ConnectsWithTheSavedWifiWhenItJoinsBeforeThirtySeconds)
{
    FakeWifiStation wifi{clock, 29900};
    StationConnection stationConnection{wifi, clock, sleeper};

    EXPECT_TRUE(stationConnection.Connect("Maison", "wifi-secret"));
    EXPECT_EQ(wifi.begunSsid, "Maison");
    EXPECT_EQ(wifi.begunPassword, "wifi-secret");
}

// US-FW-022 CA-11 : toujours pas connecté 30 s après `WiFi.begin`, le buzzer cesse d'attendre, ni avant ni après (ici, le Wi-Fi ne viendrait qu'à 60 s).
TEST_F(StationConnectionTest, GivesUpThirtySecondsAfterBeginningWhenTheWifiHasNotJoined)
{
    FakeWifiStation wifi{clock, 60000};
    StationConnection stationConnection{wifi, clock, sleeper};

    EXPECT_FALSE(stationConnection.Connect("Maison", "wifi-secret"));
    EXPECT_EQ(clock.NowMilliseconds(), 30000u);
}

class StartupModeSelectorTest : public ::testing::Test
{
protected:
    FakeConfigurationStorage storage;
    ConfigurationStore store{storage};
    NiceMock<MockGpioPinReader> pin;
    FakeClock clock;
    ClockAdvancingSleeper sleeper{clock};
    PowerOnButton powerOnButton{pin, sleeper};
    FakeWifiStation wifi{clock, 0};
    StationConnection stationConnection{wifi, clock, sleeper};
    StartupModeSelector selector{store, powerOnButton, stationConnection};

    void SaveValidConfiguration()
    {
        store.Save(ValidConfiguration());
    }
};

// US-FW-022 CA-8 : une configuration valide, le bouton relâché, le Wi-Fi enregistré rejoint : le buzzer joue avec elle.
TEST_F(StartupModeSelectorTest, PlaysWithTheSavedConfigurationOnceItsWifiHasJoined)
{
    SaveValidConfiguration();

    const std::optional<BuzzerConfiguration> configuration = selector.ConfigurationToPlay();

    ASSERT_TRUE(configuration.has_value());
    EXPECT_EQ(*configuration, ValidConfiguration());
    EXPECT_EQ(wifi.begunSsid, "Maison");
    EXPECT_EQ(wifi.begunPassword, "wifi-secret");
}

// US-FW-022 CA-9 : sans configuration valide, le buzzer n'essaie pas le Wi-Fi et entre en mode configuration.
TEST_F(StartupModeSelectorTest, EntersTheConfigurationWithoutTryingTheWifiWhenNoConfigurationIsSaved)
{
    EXPECT_FALSE(selector.ConfigurationToPlay().has_value());
    EXPECT_FALSE(wifi.begunSsid.has_value());
}

// US-FW-022 CA-10 : le bouton rouge tenu à l'allumage mène au mode configuration même avec une configuration valide, sans essayer le Wi-Fi.
TEST_F(StartupModeSelectorTest, EntersTheConfigurationWithoutTryingTheWifiWhenTheButtonIsHeldEvenWithAValidConfiguration)
{
    SaveValidConfiguration();
    ON_CALL(pin, Read()).WillByDefault(Return(true));

    EXPECT_FALSE(selector.ConfigurationToPlay().has_value());
    EXPECT_FALSE(wifi.begunSsid.has_value());
}

// US-FW-022 CA-11 : le Wi-Fi enregistré n'a pas rejoint en 30 s : mode configuration.
TEST_F(StartupModeSelectorTest, EntersTheConfigurationWhenTheSavedWifiHasNotJoinedInThirtySeconds)
{
    SaveValidConfiguration();
    wifi.connectsAt = 60000;

    EXPECT_FALSE(selector.ConfigurationToPlay().has_value());
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
