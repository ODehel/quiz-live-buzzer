#include <gtest/gtest.h>

#include <cstdint>
#include <vector>
#include "../mocks/BoardControllerFakes.h"
#include "Backlight.h"

namespace
{
using Commands = std::vector<uint8_t>;

class BacklightTest : public ::testing::Test
{
protected:
    FakeBoardController controller;
    Backlight backlight{controller};
};
}

// Décision #198 : le rétro-éclairage de l'Advance s'allume au plus fort par la commande 0 envoyée une fois au contrôleur de la
// carte (Elecrow, cartes V1.2 et V1.3, lesson-03 « 0 is the brightest backlight »).
TEST_F(BacklightTest, SwitchOnSendsTheBrightestCommandOnceToTheBoardController)
{
    backlight.SwitchOn();

    EXPECT_EQ(controller.commands, (Commands{0}));
}

// Décision #198 : un contrôleur qui ne répond pas (NACK) fait échouer l'allumage, sans réessai (comme l'ampli, décision #187).
TEST_F(BacklightTest, SwitchOnFailsWithoutRetryingWhenTheBoardControllerDoesNotAnswer)
{
    controller.answers = false;

    const bool switchedOn = backlight.SwitchOn();

    EXPECT_FALSE(switchedOn);
    EXPECT_EQ(controller.commands, (Commands{0}));
}

// Décision #198 : un contrôleur qui reçoit la commande (ACK) dit le rétro-éclairage allumé.
TEST_F(BacklightTest, SwitchOnSucceedsWhenTheBoardControllerAnswers)
{
    const bool switchedOn = backlight.SwitchOn();

    EXPECT_TRUE(switchedOn);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
