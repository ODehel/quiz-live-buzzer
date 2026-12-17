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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
