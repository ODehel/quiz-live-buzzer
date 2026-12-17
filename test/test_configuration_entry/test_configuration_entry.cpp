#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "../mocks/MockGpioPinReader.h"
#include "../mocks/StartupMocks.h"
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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
