#include <gtest/gtest.h>

#include "BluetoothRadio.h"
#include "BluetoothWindow.h"

// Compte les arrêts du Bluetooth (annonce arrêtée, pile libérée).
class FakeBluetoothRadio : public BluetoothRadio
{
public:
    int turnOffCount = 0;

    void TurnOff() override
    {
        ++turnOffCount;
    }
};

class BluetoothWindowTest : public ::testing::Test
{
protected:
    FakeBluetoothRadio radio;
    BluetoothWindow window{radio};
};

TEST_F(BluetoothWindowTest, TurnsTheBluetoothOffAtTheFirstAuthSuccess)
{
    window.OnAuthSuccess();

    EXPECT_EQ(radio.turnOffCount, 1);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
