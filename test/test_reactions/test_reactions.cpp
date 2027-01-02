#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <optional>
#include <string>
#include <vector>
#include "DisplayState.h"
#include "Reaction.h"
#include "ReactionPlayer.h"
#include "../mocks/ReactionFakes.h"
#include "../mocks/ScreenMocks.h"

// La situation d'un joueur (US-FW-014 CA-1, CA-2, CA-4, CA-7), lue dans le message et dans l'état « ce buzzer a buzzé ».
namespace
{
constexpr bool HasBuzzed = true;
constexpr bool HasNotBuzzed = false;

HubMessage McqResult()
{
    return HubMessage{"question_result"}.WithCorrectAnswer("B");
}

HubMessage SpeedResult()
{
    return HubMessage{"question_result"}.WithCorrectAnswer("La Loire");
}
}

TEST(SituationTest, AnMcqResultThatIsCorrectIsARightAnswer)
{
    EXPECT_EQ(Situation::RightAnswer, DisplayState{}.SituationFor(McqResult().WithCorrect(true).WithPlayerAnswer("B"), HasNotBuzzed));
}

TEST(SituationTest, AnMcqResultThatIsNotCorrectIsAWrongAnswerWhenThePlayerAnswered)
{
    EXPECT_EQ(Situation::WrongAnswer, DisplayState{}.SituationFor(McqResult().WithCorrect(false).WithPlayerAnswer("C"), HasNotBuzzed));
}

TEST(SituationTest, AnMcqResultWithoutPlayerAnswerIsNoAnswerWhateverTheBuzzedState)
{
    EXPECT_EQ(Situation::NoAnswer, DisplayState{}.SituationFor(McqResult().WithCorrect(false), HasNotBuzzed));
    EXPECT_EQ(Situation::NoAnswer, DisplayState{}.SituationFor(McqResult().WithCorrect(false), HasBuzzed));
}

TEST(SituationTest, ASpeedResultThatIsCorrectIsARightAnswerWhateverTheBuzzedState)
{
    EXPECT_EQ(Situation::RightAnswer, DisplayState{}.SituationFor(SpeedResult().WithCorrect(true), HasBuzzed));
    EXPECT_EQ(Situation::RightAnswer, DisplayState{}.SituationFor(SpeedResult().WithCorrect(true), HasNotBuzzed));
}

TEST(SituationTest, ASpeedResultThatIsNotCorrectIsAWrongAnswerWhenTheBuzzerBuzzed)
{
    EXPECT_EQ(Situation::WrongAnswer, DisplayState{}.SituationFor(SpeedResult().WithCorrect(false), HasBuzzed));
}

TEST(SituationTest, ASpeedResultThatIsNotCorrectIsNoAnswerWhenTheBuzzerDidNotBuzz)
{
    EXPECT_EQ(Situation::NoAnswer, DisplayState{}.SituationFor(SpeedResult().WithCorrect(false), HasNotBuzzed));
}

TEST(SituationTest, AnInvalidatedBuzzIsAnElimination)
{
    EXPECT_EQ(Situation::Eliminated, DisplayState{}.SituationFor(HubMessage{"buzz_invalidated"}, HasBuzzed));
}

// CA-7 : on n'invente pas une situation que le message ne dit pas.
TEST(SituationTest, AResultWithoutACorrectFlagHasNoSituation)
{
    EXPECT_EQ(std::nullopt, DisplayState{}.SituationFor(McqResult().WithPlayerAnswer("B"), HasBuzzed));
    EXPECT_EQ(std::nullopt, DisplayState{}.SituationFor(SpeedResult(), HasBuzzed));
}

TEST(SituationTest, AResultWithoutACorrectAnswerHasNoSituation)
{
    EXPECT_EQ(std::nullopt, DisplayState{}.SituationFor(HubMessage{"question_result"}.WithCorrect(true), HasBuzzed));
}

TEST(SituationTest, AnotherMessageHasNoSituation)
{
    EXPECT_EQ(std::nullopt, DisplayState{}.SituationFor(HubMessage{"question_open"}.WithCorrect(true).WithCorrectAnswer("B"), HasBuzzed));
}

// CA-3, CA-4, CA-10 : les réactions de chaque situation, leur libellé et le fichier de leur visage ; « Aïe ! » n'est que celle d'un buzz invalidé (décision #27).
TEST(ReactionsTest, ARightAnswerHasFiveReactions)
{
    const std::vector<Reaction> expected{{"Bravo !", "ravi.png"}, {"Excellent !", "hilare.png"}, {"Magnifique !", "amoureux.png"}, {"Facile !", "malin.png"}, {"Et voilà !", "taquin.png"}};
    EXPECT_EQ(expected, Reactions::For(Situation::RightAnswer));
}

TEST(ReactionsTest, AWrongAnswerHasThreeReactions)
{
    const std::vector<Reaction> expected{{"Raté…", "decu.png"}, {"Zut !", "en-colere.png"}, {"Oh non…", "depite.png"}};
    EXPECT_EQ(expected, Reactions::For(Situation::WrongAnswer));
}

TEST(ReactionsTest, NoAnswerHasOneReaction)
{
    EXPECT_EQ((std::vector<Reaction>{{"Pas de réponse", "endormi.png"}}), Reactions::For(Situation::NoAnswer));
}

TEST(ReactionsTest, AnEliminationHasOneReaction)
{
    EXPECT_EQ((std::vector<Reaction>{{"Aïe !", "sonne.png"}}), Reactions::For(Situation::Eliminated));
}

// Le joueur de réactions contre la dalle (CA-3 à CA-7, CA-12). L'heure est celle du tour de `loop()`, comme pour le clignotement (US-FW-016 CA-1).
class ReactionPlayerTest : public ::testing::Test
{
protected:
    const TopBar lea = TopBar::ForPlayer("Léa");
    const ScreenModel result = TextScreen{"Bonne réponse : B"};
    const ScreenModel ranking = RankingScreen{"Classement provisoire", {{1, "Léa", 10}}};

    RecordingScreen screen;
    testing::StrictMock<MockRegionRedrawer> regionRedrawer;
    FakeReactionDisplay reactionDisplay;
    FakeRandomSource randomSource;
    ReactionPlayer player{screen, regionRedrawer, reactionDisplay, randomSource};

    // Un résultat reçu pendant le tour commencé à `turn`.
    void ReactAt(unsigned long turn, Situation situation = Situation::RightAnswer)
    {
        player.ReactBeforeTheNextScreen(situation);
        player.Display(lea, result);
        player.Animate(turn);
    }
};

TEST_F(ReactionPlayerTest, AScreenWithoutAReactionIsShownAtOnce)
{
    player.Display(lea, result);

    EXPECT_EQ(std::vector<ScreenModel>{result}, screen.screens);
    EXPECT_TRUE(reactionDisplay.reactions.empty());
}

TEST_F(ReactionPlayerTest, TheReactionIsShownUnderTheTopBarInsteadOfTheScreen)
{
    ReactAt(5000);

    EXPECT_EQ((std::vector<Reaction>{{"Bravo !", "ravi.png"}}), reactionDisplay.reactions);
    EXPECT_EQ(std::vector<TopBar>{lea}, reactionDisplay.topBars);
    EXPECT_TRUE(screen.screens.empty());
}

TEST_F(ReactionPlayerTest, TheReactionIsDrawnAmongAllThoseOfTheSituation)
{
    randomSource.drawn = 2;

    ReactAt(0, Situation::WrongAnswer);

    EXPECT_EQ(3u, randomSource.lastCount);
    EXPECT_EQ((std::vector<Reaction>{{"Oh non…", "depite.png"}}), reactionDisplay.reactions);
}

// CA-5, les deux côtés de la borne.
TEST_F(ReactionPlayerTest, TheScreenStillWaitsAfter1999Milliseconds)
{
    ReactAt(5000);

    player.Animate(6999);

    EXPECT_TRUE(screen.screens.empty());
}

TEST_F(ReactionPlayerTest, TheScreenIsShownOnceWithItsTopBarAfter2000Milliseconds)
{
    ReactAt(5000);

    player.Animate(7000);
    player.Animate(7001);

    EXPECT_EQ(std::vector<ScreenModel>{result}, screen.screens);
    EXPECT_EQ(std::vector<TopBar>{lea}, screen.topBars);
}

TEST_F(ReactionPlayerTest, TheReactionLastsAsLongWhenTheClockOverflows)
{
    const unsigned long start = static_cast<unsigned long>(0) - 1000;
    ReactAt(start);

    player.Animate(999);
    EXPECT_TRUE(screen.screens.empty());

    player.Animate(1000);
    EXPECT_EQ(std::vector<ScreenModel>{result}, screen.screens);
}

// CA-6 : l'écran suivant remplace la réaction, l'écran qui attendait n'est jamais posé.
TEST_F(ReactionPlayerTest, AnotherScreenReplacesTheReactionAndTheWaitingScreen)
{
    ReactAt(0);
    player.Animate(1000);

    player.Display(lea, ranking);
    player.Animate(2000);

    EXPECT_EQ(std::vector<ScreenModel>{ranking}, screen.screens);
}

TEST_F(ReactionPlayerTest, ANewReactionReplacesTheOneBeforeAndLastsItsOwnTime)
{
    ReactAt(0, Situation::Eliminated);

    ReactAt(1500, Situation::WrongAnswer);
    player.Animate(3499);
    EXPECT_EQ((std::vector<Reaction>{{"Aïe !", "sonne.png"}, {"Raté…", "decu.png"}}), reactionDisplay.reactions);
    EXPECT_TRUE(screen.screens.empty());

    player.Animate(3500);
    EXPECT_EQ(std::vector<ScreenModel>{result}, screen.screens);
}

// CA-7, CA-11 : sans image, l'écran d'emblée, même quand il interrompt une réaction, et une seule fois.
TEST_F(ReactionPlayerTest, AReactionWithoutImageShowsTheScreenAtOnce)
{
    ReactAt(0);
    reactionDisplay.hasImages = false;

    ReactAt(1000);
    player.Animate(3000);

    EXPECT_EQ(std::vector<ScreenModel>{result}, screen.screens);
}

// CA-12 : le Basic n'a pas d'images.
TEST_F(ReactionPlayerTest, ABoardWithoutImagesShowsTheScreenAtOnce)
{
    NoReactionDisplay noReactionDisplay;
    ReactionPlayer playerWithoutImages{screen, regionRedrawer, noReactionDisplay, randomSource};

    playerWithoutImages.ReactBeforeTheNextScreen(Situation::RightAnswer);
    playerWithoutImages.Display(lea, result);

    EXPECT_EQ(std::vector<ScreenModel>{result}, screen.screens);
}

// L'écran qui attend est déjà animé par `RetainingScreen` : ses redessins ne paraissent pas sur la réaction (le mock strict refuse tout appel).
TEST_F(ReactionPlayerTest, NoRegionIsRedrawnOverTheReaction)
{
    ReactAt(0);

    player.RedrawHighlightedZone(MarkedZonesScreen{}, BlinkPhase::Off);
    player.RedrawBanner(SpeedResultScreen{}, BlinkPhase::Off);
}

TEST_F(ReactionPlayerTest, TheRegionsAreRedrawnWithoutAReaction)
{
    EXPECT_CALL(regionRedrawer, RedrawHighlightedZone(MarkedZonesScreen{}, BlinkPhase::Off));
    EXPECT_CALL(regionRedrawer, RedrawCountdown(testing::Matcher<const ZonesScreen &>(ZonesScreen{})));
    EXPECT_CALL(regionRedrawer, RedrawCountdown(MarkedZonesScreen{}, BlinkPhase::Off));
    EXPECT_CALL(regionRedrawer, RedrawCountdown(testing::Matcher<const SpeedOpeningScreen &>(SpeedOpeningScreen{})));
    EXPECT_CALL(regionRedrawer, RedrawBanner(testing::Matcher<const StatusBannerScreen &>(StatusBannerScreen{}), BlinkPhase::Off));
    EXPECT_CALL(regionRedrawer, RedrawBanner(testing::Matcher<const SpeedResultScreen &>(SpeedResultScreen{}), BlinkPhase::Off));

    player.RedrawHighlightedZone(MarkedZonesScreen{}, BlinkPhase::Off);
    player.RedrawCountdown(ZonesScreen{});
    player.RedrawCountdown(MarkedZonesScreen{}, BlinkPhase::Off);
    player.RedrawCountdown(SpeedOpeningScreen{});
    player.RedrawBanner(StatusBannerScreen{}, BlinkPhase::Off);
    player.RedrawBanner(SpeedResultScreen{}, BlinkPhase::Off);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
