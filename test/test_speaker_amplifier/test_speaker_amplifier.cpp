#include <gtest/gtest.h>

#include <cstdint>
#include <vector>
#include "../mocks/BoardControllerFakes.h"
#include "SpeakerAmplifier.h"

namespace
{
using Commands = std::vector<uint8_t>;

class SpeakerAmplifierTest : public ::testing::Test
{
protected:
    FakeBoardController controller;
    SpeakerAmplifier amplifier{controller};
};
}

// US-FW-021 CA-13 : l'ampli s'allume par la commande 248 envoyée une fois au contrôleur de la carte (Elecrow, cartes V1.2 et
// V1.3, exemple lesson-02 « 248 : Turn on the speaker »).
TEST_F(SpeakerAmplifierTest, SwitchOnSendsTheSwitchOnCommandOnceToTheBoardController)
{
    amplifier.SwitchOn();

    EXPECT_EQ(controller.commands, (Commands{248}));
}

// US-FW-021 CA-13 : un contrôleur qui ne répond pas (NACK) fait échouer l'allumage, sans réessai (choix d'Olivier du
// 2026-12-13, constat 2).
TEST_F(SpeakerAmplifierTest, SwitchOnFailsWithoutRetryingWhenTheBoardControllerDoesNotAnswer)
{
    controller.answers = false;

    const bool switchedOn = amplifier.SwitchOn();

    EXPECT_FALSE(switchedOn);
    EXPECT_EQ(controller.commands, (Commands{248}));
}

// US-FW-021 CA-13 : un contrôleur qui reçoit la commande (ACK) dit l'ampli allumé.
TEST_F(SpeakerAmplifierTest, SwitchOnSucceedsWhenTheBoardControllerAnswers)
{
    const bool switchedOn = amplifier.SwitchOn();

    EXPECT_TRUE(switchedOn);
}

// US-FW-021 CA-13 : l'ampli se coupe par la commande 249 envoyée une fois au contrôleur (Elecrow, cartes V1.2 et V1.3, exemple
// lesson-10 « 249 : Turn off the speaker », envoyée après la lecture contre le souffle).
TEST_F(SpeakerAmplifierTest, SwitchOffSendsTheSwitchOffCommandOnceToTheBoardController)
{
    amplifier.SwitchOff();

    EXPECT_EQ(controller.commands, (Commands{249}));
}

// US-FW-021 CA-13 : un contrôleur qui ne répond pas (NACK) fait échouer la coupure, sans réessai.
TEST_F(SpeakerAmplifierTest, SwitchOffFailsWithoutRetryingWhenTheBoardControllerDoesNotAnswer)
{
    controller.answers = false;

    const bool switchedOff = amplifier.SwitchOff();

    EXPECT_FALSE(switchedOff);
    EXPECT_EQ(controller.commands, (Commands{249}));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
