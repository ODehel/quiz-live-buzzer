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
