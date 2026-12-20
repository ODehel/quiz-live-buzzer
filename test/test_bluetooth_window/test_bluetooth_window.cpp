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

// Avant tout `auth_success`, y compris après un `401` ou un `400` au login, qui n'en amènent pas : le buzzer reste appairable.
TEST_F(BluetoothWindowTest, LeavesTheBluetoothOnBeforeAnyAuthSuccess)
{
    EXPECT_EQ(radio.turnOffCount, 0);
}

TEST_F(BluetoothWindowTest, TurnsTheBluetoothOffAtTheFirstAuthSuccess)
{
    window.OnAuthSuccess();

    EXPECT_EQ(radio.turnOffCount, 1);
}

// Une coupure en partie (US-FW-015) puis une reconnexion amènent un nouvel `auth_success` : la pile, déjà libérée, n'est pas arrêtée une seconde fois.
TEST_F(BluetoothWindowTest, DoesNotTurnTheBluetoothOffAgainAtALaterAuthSuccess)
{
    window.OnAuthSuccess();

    window.OnAuthSuccess();

    EXPECT_EQ(radio.turnOffCount, 1);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
