#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>
#include "../mocks/BoardControllerFakes.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/SoundMocks.h"
#include "AmplifiedSoundPlayer.h"
#include "SpeakerAmplifier.h"

namespace
{
using Commands = std::vector<uint8_t>;
using Sounds = std::vector<std::string>;

constexpr uint8_t switchOn = 248;
constexpr uint8_t switchOff = 249;

class AmplifiedSoundPlayerTest : public ::testing::Test
{
protected:
    FakeSoundPlayer inner;
    FakeBoardController controller;
    SpeakerAmplifier amplifier{controller};
    FakeClock clock;
    AmplifiedSoundPlayer player{inner, amplifier, clock};
};
}

// US-FW-021 CA-13 : l'ampli est coupé entre deux sons ; un son système demandé l'allume d'abord (commande 248), puis le lecteur
// le joue.
TEST_F(AmplifiedSoundPlayerTest, PlayingASystemSoundSwitchesTheAmplifierOnThenPlaysIt)
{
    const bool started = player.Play("ambience");

    EXPECT_TRUE(started);
    EXPECT_EQ(controller.commands, (Commands{switchOn}));
    EXPECT_EQ(inner.attempts, (Sounds{"ambience"}));
}

// US-FW-021 CA-13 : un son distant l'allume de même.
TEST_F(AmplifiedSoundPlayerTest, PlayingAUrlSwitchesTheAmplifierOnThenPlaysIt)
{
    const bool started = player.PlayUrl("/jingles/1");

    EXPECT_TRUE(started);
    EXPECT_EQ(controller.commands, (Commands{switchOn}));
    EXPECT_EQ(inner.urlAttempts, (Sounds{"/jingles/1"}));
}

// US-FW-021 CA-13 : un son qui ne démarre pas (CA-8) le dit tel quel.
TEST_F(AmplifiedSoundPlayerTest, ASoundThatCannotStartIsReportedAsSuch)
{
    inner.failing = {"missing"};

    EXPECT_FALSE(player.Play("missing"));
}

// US-FW-021 CA-13 : un ampli déjà allumé n'est pas rallumé par le son suivant.
TEST_F(AmplifiedSoundPlayerTest, ASecondSoundWhileTheAmplifierIsOnDoesNotSwitchItOnAgain)
{
    player.Play("first");
    player.Play("second");

    EXPECT_EQ(controller.commands, (Commands{switchOn}));
}

// US-FW-021 CA-5 : l'arrêt et l'état du son sont ceux du lecteur enveloppé.
TEST_F(AmplifiedSoundPlayerTest, StopAndIsPlayingAreThoseOfTheWrappedPlayer)
{
    player.Play("ambience");
    EXPECT_TRUE(player.IsPlaying());

    player.Stop();

    EXPECT_FALSE(player.IsPlaying());
    EXPECT_EQ(inner.stops, 1);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
