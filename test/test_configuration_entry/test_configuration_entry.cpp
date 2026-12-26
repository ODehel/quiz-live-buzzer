#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <optional>
#include <string>
#include "../mocks/ConfigurationFakes.h"
#include "../mocks/MockGpioPinReader.h"
#include "../mocks/ScreenMocks.h"
#include "../mocks/StartupMocks.h"
#include "ConfigurationModeEntry.h"
#include "PowerOnButton.h"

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

// Le point d'accès ouvert, son nom et son mot de passe retenus.
class FakeAccessPoint : public AccessPoint
{
public:
    std::optional<std::string> openedName;
    std::optional<std::string> openedPassword;

    void Open(const std::string &name, const std::string &password) override
    {
        openedName = name;
        openedPassword = password;
    }
};

class ConfigurationModeEntryTest : public ::testing::Test
{
protected:
    FakeAccessPoint accessPoint;
    // Treize nombres : un second tirage donnerait un autre mot de passe.
    SequenceRandomSource random{{10, 33, 0, 7, 26, 11, 2, 4, 30, 19, 17, 3, 5}};
    NiceMock<MockScreen> screen;
    ConfigurationScreenDisplay configurationScreenDisplay{screen};
    ConfigurationModeEntry entry{accessPoint, random, configurationScreenDisplay};
    const MacAddress mac{0x24, 0x6f, 0x28, 0x01, 0x7a, 0x3f};
};

// US-FW-022 CA-12 : le point d'accès WPA2 porte le nom tiré de la MAC et un mot de passe tiré à l'entrée.
TEST_F(ConfigurationModeEntryTest, OpensTheAccessPointNamedAfterTheMacWithADrawnPassword)
{
    entry.Enter(mac);

    EXPECT_EQ(accessPoint.openedName, "BuzzOLive-7A3F");
    EXPECT_EQ(accessPoint.openedPassword, "k9ah2lce6trd");
}

// US-FW-022 CA-12 et CA-1 : D6 montre le QR qui rejoint ce point d'accès, avec le même mot de passe (tiré une seule fois).
TEST_F(ConfigurationModeEntryTest, ShowsTheConfigurationScreenWithTheQrTextOfThatAccessPoint)
{
    EXPECT_CALL(screen, Display(TopBar::ForPlayer("").WithLinkCut(), ScreenModel{ConfigurationScreen{"Configuration", "WIFI:T:WPA;S:BuzzOLive-7A3F;P:k9ah2lce6trd;;"}}))
        .Times(1);

    entry.Enter(mac);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
