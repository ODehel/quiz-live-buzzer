#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <optional>
#include <string>
#include <tuple>
#include <vector>
#include "DisplayState.h"
#include "Reaction.h"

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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
