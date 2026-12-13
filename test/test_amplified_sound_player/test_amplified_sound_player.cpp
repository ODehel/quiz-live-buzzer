#include <gtest/gtest.h>

#include <climits>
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

// US-FW-021 CA-13 : tant qu'un son joue, l'ampli reste allumé, quel que soit le temps écoulé.
TEST_F(AmplifiedSoundPlayerTest, TheAmplifierStaysOnWhileASoundIsPlaying)
{
    player.Play("ambience");

    player.Advance();
    clock.Advance(60000);
    player.Advance();

    EXPECT_EQ(controller.commands, (Commands{switchOn}));
}

// US-FW-021 CA-13 : un son fini, l'ampli est coupé après 150 ms, pour laisser jouer ce que garde le haut-parleur (128 ms à 16 kHz,
// dette « tampons non mesurés »).
TEST_F(AmplifiedSoundPlayerTest, TheAmplifierIsSwitchedOffOnceTheSoundHasBeenOverFor150Milliseconds)
{
    player.Play("jingle");
    inner.Finish();
    player.Advance();

    clock.Advance(149);
    player.Advance();
    EXPECT_EQ(controller.commands, (Commands{switchOn}));

    clock.Advance(1);
    player.Advance();
    EXPECT_EQ(controller.commands, (Commands{switchOn, switchOff}));
}

// US-FW-021 CA-13 : le délai court depuis le premier tour qui voit le son fini, pas depuis son lancement.
TEST_F(AmplifiedSoundPlayerTest, TheGracePeriodRunsFromTheFirstTurnThatSeesTheSoundOver)
{
    player.Play("jingle");
    clock.Advance(5000);
    inner.Finish();
    player.Advance();

    EXPECT_EQ(controller.commands, (Commands{switchOn}));
}

// US-FW-021 CA-13 : une fois coupé, l'ampli n'est pas recoupé à chaque tour.
TEST_F(AmplifiedSoundPlayerTest, TheAmplifierIsSwitchedOffOnlyOnce)
{
    player.Play("jingle");
    inner.Finish();
    player.Advance();
    clock.Advance(150);
    player.Advance();

    clock.Advance(1000);
    player.Advance();

    EXPECT_EQ(controller.commands, (Commands{switchOn, switchOff}));
}

// US-FW-021 CA-13 : un lecteur qui n'a rien joué n'a rien allumé, donc rien à couper.
TEST_F(AmplifiedSoundPlayerTest, NothingIsSwitchedOffWhenNothingWasEverPlayed)
{
    player.Advance();
    clock.Advance(1000);
    player.Advance();

    EXPECT_TRUE(controller.commands.empty());
}

// US-FW-021 CA-13 : le son suivant rallume l'ampli coupé.
TEST_F(AmplifiedSoundPlayerTest, TheNextSoundSwitchesTheAmplifierBackOn)
{
    player.Play("first");
    inner.Finish();
    player.Advance();
    clock.Advance(150);
    player.Advance();

    player.Play("second");

    EXPECT_EQ(controller.commands, (Commands{switchOn, switchOff, switchOn}));
}

// US-FW-021 CA-13 : un son lancé dans le délai de grâce garde l'ampli allumé, sans le couper ni le rallumer.
TEST_F(AmplifiedSoundPlayerTest, ASoundStartedWithinTheGracePeriodKeepsTheAmplifierOn)
{
    player.Play("first");
    inner.Finish();
    player.Advance();
    clock.Advance(100);

    player.Play("second");
    clock.Advance(100);
    player.Advance();

    EXPECT_EQ(controller.commands, (Commands{switchOn}));
}

// US-FW-021 CA-13 : le délai de grâce repart de zéro quand un son a repris entre-temps, même sans tour entre son lancement et sa fin.
TEST_F(AmplifiedSoundPlayerTest, TheGracePeriodStartsAgainAfterASoundStartedWithinIt)
{
    player.Play("first");
    inner.Finish();
    player.Advance();
    clock.Advance(100);
    player.Play("second");
    inner.Finish();
    player.Advance();

    clock.Advance(100);
    player.Advance();

    EXPECT_EQ(controller.commands, (Commands{switchOn}));
}

// US-FW-021 CA-13 : un son que le lecteur n'a pas pu démarrer (CA-8) laisse l'ampli allumé, qui est coupé après le délai de grâce.
TEST_F(AmplifiedSoundPlayerTest, ASoundThatCannotStartLeavesAnAmplifierThatIsSwitchedOffAfterTheGracePeriod)
{
    inner.failing = {"missing"};
    player.Play("missing");
    player.Advance();

    clock.Advance(150);
    player.Advance();

    EXPECT_EQ(controller.commands, (Commands{switchOn, switchOff}));
}

// US-FW-021 CA-13 : un ampli qui ne répond pas à l'allumage n'empêche pas le son (choix d'Olivier du 2026-12-13), sans réessai ;
// le son suivant retente l'allumage.
TEST_F(AmplifiedSoundPlayerTest, AnAmplifierThatDoesNotAnswerStillLetsTheSoundPlayAndIsTriedAgainByTheNextOne)
{
    controller.answers = false;

    const bool started = player.Play("first");
    player.Play("second");

    EXPECT_TRUE(started);
    EXPECT_EQ(controller.commands, (Commands{switchOn, switchOn}));
}

// US-FW-021 CA-13 : un ampli qui ne répond pas à la coupure n'est pas recoupé à chaque tour ; le son suivant le rallume.
TEST_F(AmplifiedSoundPlayerTest, AnAmplifierThatDoesNotAnswerTheSwitchOffIsNotCutAgain)
{
    player.Play("first");
    inner.Finish();
    player.Advance();
    controller.answers = false;
    clock.Advance(150);
    player.Advance();

    clock.Advance(1000);
    player.Advance();
    player.Play("second");

    EXPECT_EQ(controller.commands, (Commands{switchOn, switchOff, switchOn}));
}

// US-FW-021 CA-13 : le compteur de millisecondes déborde au bout de 49 jours ; le délai se lit par différence.
TEST_F(AmplifiedSoundPlayerTest, TheGracePeriodSurvivesTheClockCounterWrappingAround)
{
    clock.SetNow(ULONG_MAX - 50);
    player.Play("jingle");
    inner.Finish();
    player.Advance();

    clock.Advance(150);
    player.Advance();

    EXPECT_EQ(controller.commands, (Commands{switchOn, switchOff}));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
