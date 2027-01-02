#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <optional>
#include <string>
#include <vector>
#include "AnimatorSequence.h"
#include "CharacterModel.h"
#include "DisplayState.h"
#include "LcdRenderer.h"
#include "Reaction.h"
#include "ReactionPlayer.h"
#include "RetainingScreen.h"
#include "ScreenLocalFeedback.h"
#include "TappableZonesScreen.h"
#include "../mocks/GameMocks.h"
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

// `player_answer` est repris tel quel, même hors `A` à `D` (US-FW-013 CA-2) : un texte, même vide, est une réponse.
TEST(SituationTest, AnMcqAnswerThatIsNotALetterOfTheQuestionIsStillAnAnswer)
{
    EXPECT_EQ(Situation::WrongAnswer, DisplayState{}.SituationFor(McqResult().WithCorrect(false).WithPlayerAnswer("E"), HasNotBuzzed));
    EXPECT_EQ(Situation::WrongAnswer, DisplayState{}.SituationFor(McqResult().WithCorrect(false).WithPlayerAnswer(""), HasNotBuzzed));
}

TEST(SituationTest, AnMcqResultThatIsCorrectIsARightAnswerEvenWithoutPlayerAnswer)
{
    EXPECT_EQ(Situation::RightAnswer, DisplayState{}.SituationFor(McqResult().WithCorrect(true), HasNotBuzzed));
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
    EXPECT_EQ(expected, Reactions::For(Situation::RightAnswer, CharacterModel::Male));
}

TEST(ReactionsTest, AWrongAnswerHasThreeReactions)
{
    const std::vector<Reaction> expected{{"Raté…", "decu.png"}, {"Zut !", "en-colere.png"}, {"Oh non…", "depite.png"}};
    EXPECT_EQ(expected, Reactions::For(Situation::WrongAnswer, CharacterModel::Male));
}

TEST(ReactionsTest, NoAnswerHasOneReaction)
{
    EXPECT_EQ((std::vector<Reaction>{{"Pas de réponse", "endormi.png"}}), Reactions::For(Situation::NoAnswer, CharacterModel::Male));
}

TEST(ReactionsTest, AnEliminationHasOneReaction)
{
    EXPECT_EQ((std::vector<Reaction>{{"Aïe !", "sonne.png"}}), Reactions::For(Situation::Eliminated, CharacterModel::Male));
}

// CA-9, CA-10 : les mêmes réactions et les mêmes libellés, avec le visage de l'autre modèle.
TEST(ReactionsTest, TheFemaleCharacterHasTheSameReactionsWithItsOwnImages)
{
    EXPECT_EQ((std::vector<Reaction>{{"Bravo !", "ravi-f.png"}, {"Excellent !", "hilare-f.png"}, {"Magnifique !", "amoureux-f.png"}, {"Facile !", "malin-f.png"}, {"Et voilà !", "taquin-f.png"}}),
              Reactions::For(Situation::RightAnswer, CharacterModel::Female));
    EXPECT_EQ((std::vector<Reaction>{{"Raté…", "decu-f.png"}, {"Zut !", "en-colere-f.png"}, {"Oh non…", "depite-f.png"}}), Reactions::For(Situation::WrongAnswer, CharacterModel::Female));
    EXPECT_EQ((std::vector<Reaction>{{"Pas de réponse", "endormi-f.png"}}), Reactions::For(Situation::NoAnswer, CharacterModel::Female));
    EXPECT_EQ((std::vector<Reaction>{{"Aïe !", "sonne-f.png"}}), Reactions::For(Situation::Eliminated, CharacterModel::Female));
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
    CharacterModel character = CharacterModel::Male;
    ReactionPlayer player{screen, regionRedrawer, reactionDisplay, randomSource, character};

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

// CA-9 : le personnage est lu quand il réagit, la configuration n'étant chargée qu'après la construction (`setup()`).
TEST_F(ReactionPlayerTest, TheReactionIsThatOfTheCharacterOfTheBuzzer)
{
    character = CharacterModel::Female;

    ReactAt(0);

    EXPECT_EQ((std::vector<Reaction>{{"Bravo !", "ravi-f.png"}}), reactionDisplay.reactions);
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
    ReactionPlayer playerWithoutImages{screen, regionRedrawer, noReactionDisplay, randomSource, character};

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

// Les messages du hub jusqu'à la dalle, câblés comme dans `main.cpp` : ce qui déclenche, retient ou remplace une réaction.
class ReactionWiringTest : public ::testing::Test
{
protected:
    RecordingScreen panel;
    testing::NiceMock<MockRegionRedrawer> regionRedrawer;
    FakeReactionDisplay reactionDisplay;
    FakeRandomSource randomSource;
    const CharacterModel character = CharacterModel::Male;
    ReactionPlayer reactionPlayer{panel, regionRedrawer, reactionDisplay, randomSource, character};
    TappableZonesScreen tappableZonesScreen{reactionPlayer, 800, 480};
    RetainingScreen retainingScreen{tappableZonesScreen, reactionPlayer};
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    LcdRenderer lcdRenderer{retainingScreen, armedModeReader, visibleTopBar, buzzedState, retainingScreen, retainingScreen};
    ScreenLocalFeedback localFeedback{retainingScreen, visibleTopBar, retainingScreen, buzzedState};

    void SetUp() override
    {
        lcdRenderer.UseReactionRequests(reactionPlayer);
    }

    // Un tour de `loop()` après les messages, dans l'ordre de `main.cpp`.
    void TurnAt(unsigned long now)
    {
        reactionPlayer.Animate(now);
        retainingScreen.Animate(now);
    }

    std::vector<std::string> ShownLabels() const
    {
        std::vector<std::string> labels;
        for (const Reaction &reaction : reactionDisplay.reactions)
            labels.push_back(reaction.label);
        return labels;
    }
};

TEST_F(ReactionWiringTest, TheResultOfAnMcqQuestionWaitsForTheReaction)
{
    lcdRenderer.Apply(McqResult().WithCorrect(true).WithPlayerAnswer("B"));
    TurnAt(0);
    EXPECT_EQ(std::vector<std::string>{"Bravo !"}, ShownLabels());
    EXPECT_TRUE(panel.screens.empty());

    TurnAt(2000);
    ASSERT_EQ(1u, panel.screens.size());
    EXPECT_EQ("Bonne réponse : B\nVotre réponse : B", std::get<TextScreen>(panel.screens[0]).text.Plain());
}

// CA-2 : l'état « ce buzzer a buzzé » est celui de la réception.
TEST_F(ReactionWiringTest, TheLoserOfASpeedQuestionSeesAWrongAnswer)
{
    buzzedState.MarkBuzzed();

    lcdRenderer.Apply(SpeedResult().WithCorrect(false));

    EXPECT_EQ(std::vector<std::string>{"Raté…"}, ShownLabels());
}

TEST_F(ReactionWiringTest, AResultWithoutSituationIsShownAtOnce)
{
    lcdRenderer.Apply(McqResult().WithPlayerAnswer("B"));

    EXPECT_TRUE(reactionDisplay.reactions.empty());
    EXPECT_EQ(1u, panel.screens.size());
}

// CA-4 et CA-6, le cas réel du dernier joueur invalidé (US-012 CA-25) : le résultat suit de quelques millisecondes.
TEST_F(ReactionWiringTest, TheResultThatFollowsAnInvalidatedBuzzReplacesItsReaction)
{
    buzzedState.MarkBuzzed();
    lcdRenderer.Apply(HubMessage{"buzz_invalidated"});
    TurnAt(0);

    lcdRenderer.Apply(SpeedResult().WithCorrect(false));
    TurnAt(10);
    TurnAt(2000);
    EXPECT_EQ((std::vector<std::string>{"Aïe !", "Raté…"}), ShownLabels());
    EXPECT_TRUE(panel.screens.empty());

    TurnAt(2010);
    ASSERT_EQ(1u, panel.screens.size());
    EXPECT_TRUE(std::holds_alternative<SpeedResultScreen>(panel.screens[0]));
}

TEST_F(ReactionWiringTest, TheEliminationScreenFollowsItsReaction)
{
    lcdRenderer.Apply(HubMessage{"buzz_invalidated"});
    TurnAt(0);
    TurnAt(2000);

    ASSERT_EQ(1u, panel.screens.size());
    EXPECT_EQ("Raté…\nÉliminé pour cette question", std::get<TextScreen>(panel.screens[0]).text.Plain());
}

TEST_F(ReactionWiringTest, AMessageWithoutScreenNeitherInterruptsNorProlongsTheReaction)
{
    lcdRenderer.Apply(SpeedResult().WithCorrect(true));
    TurnAt(0);

    lcdRenderer.Apply(HubMessage{"timer_tick"}.WithRemainingSeconds(3));
    lcdRenderer.Apply(HubMessage{"unknown_type"});
    TurnAt(1000);
    EXPECT_TRUE(panel.screens.empty());

    TurnAt(2000);
    EXPECT_EQ(1u, panel.screens.size());
}

// CA-6, US-FW-018 CA-7.
TEST_F(ReactionWiringTest, ThePodiumReplacesTheReactionAndTheResult)
{
    lcdRenderer.Apply(SpeedResult().WithCorrect(true));
    TurnAt(0);

    lcdRenderer.Apply(HubMessage{"game_completed"}.WithRanking({}));
    TurnAt(1000);
    TurnAt(2000);

    ASSERT_EQ(1u, panel.screens.size());
    EXPECT_TRUE(std::holds_alternative<PodiumScreen>(panel.screens[0]));
}

// US-FW-015 CA-5 : la coupure atténue le résultat qui attendait, pas l'image.
TEST_F(ReactionWiringTest, ALostConnectionReplacesTheReactionAndDimsTheWaitingResult)
{
    lcdRenderer.Apply(SpeedResult().WithCorrect(true));
    TurnAt(0);
    TurnAt(1000);

    lcdRenderer.ShowLinkLost();
    TurnAt(2000);

    ASSERT_EQ(1u, panel.screens.size());
    EXPECT_EQ("La Loire", std::get<ConnectionLostScreen>(panel.screens[0]).dimmed.answer);
}

// Un buzzer resté armé dont le joueur appuie pendant la réaction (constat « Appui local pendant une réaction »).
TEST_F(ReactionWiringTest, ALocalPressReplacesTheReactionAndTheWaitingScreen)
{
    lcdRenderer.Apply(SpeedResult().WithCorrect(true));
    TurnAt(0);

    localFeedback.AcknowledgeBuzz();
    TurnAt(2000);

    ASSERT_EQ(1u, panel.screens.size());
    EXPECT_TRUE(std::holds_alternative<BuzzSentScreen>(panel.screens[0]));
}

// CA-8.
TEST_F(ReactionWiringTest, TheZonesAreInactiveDuringTheReaction)
{
    lcdRenderer.Apply(HubMessage{"question_choices"}.WithChoices({"Monet", "Manet", "Renoir", "Cézanne"}));
    ASSERT_EQ(4u, tappableZonesScreen.Zones().size());

    lcdRenderer.Apply(McqResult().WithCorrect(false));

    EXPECT_EQ(std::vector<std::string>{"Pas de réponse"}, ShownLabels());
    EXPECT_TRUE(tappableZonesScreen.Zones().empty());
}

// US-FW-016 CA-4, CA-7 : le résultat paraît allumé à la fin de la réaction, puis clignote.
TEST_F(ReactionWiringTest, TheResultStartsLitAfterTheReactionAndBlinks)
{
    lcdRenderer.Apply(SpeedResult().WithCorrect(true));
    for (unsigned long now = 0; now < 2000; now += 100)
        TurnAt(now);
    BlinkPhase lastPhase = BlinkPhase::Lit;
    ON_CALL(regionRedrawer, RedrawBanner(testing::Matcher<const SpeedResultScreen &>(testing::_), testing::_)).WillByDefault(testing::SaveArg<1>(&lastPhase));

    for (unsigned long now = 2000; now < 2500; now += 100)
        TurnAt(now);
    EXPECT_EQ(BlinkPhase::Lit, lastPhase);

    TurnAt(2500);
    EXPECT_EQ(BlinkPhase::Off, lastPhase);
}

// L'heure du tour est donnée à plusieurs animateurs, dans l'ordre : la fin de la réaction pose le résultat avant que son clignotement soit calculé (CA-5).
TEST(AnimatorSequenceTest, TheTurnIsGivenToTheFirstAnimatorThenToTheSecond)
{
    class RecordingAnimator : public ScreenAnimator
    {
    private:
        std::vector<std::string> &calls;
        const std::string name;

    public:
        RecordingAnimator(std::vector<std::string> &calls, std::string name) : calls(calls), name(std::move(name))
        {
        }

        void Animate(unsigned long nowMilliseconds) override
        {
            calls.push_back(name + " at " + std::to_string(nowMilliseconds));
        }
    };
    std::vector<std::string> calls;
    RecordingAnimator first{calls, "first"};
    RecordingAnimator second{calls, "second"};
    AnimatorSequence sequence{first, second};

    sequence.Animate(1234);

    EXPECT_THAT(calls, testing::ElementsAre("first at 1234", "second at 1234"));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
