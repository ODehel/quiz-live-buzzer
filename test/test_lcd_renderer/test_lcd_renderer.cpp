#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <tuple>
#include "LcdRenderer.h"
#include "../mocks/ScreenMocks.h"
#include "../mocks/GameMocks.h"
#include "../mocks/CountdownAdjusterMocks.h"
#include "../mocks/RetainedZonesEraserMocks.h"
#include "../mocks/ExpectedTexts.h"

namespace
{
// Avant tout `auth_success` : le bandeau de l'init, nom vide, liaison « coupée » (US-FW-009 CA-3 et CA-4).
const TopBar InitTopBar = ScreenPresenter{}.TopBarForInit();

// « À toi ! » (US-FW-012 CA-8) : le bandeau d'état, avec le pied « Réponds à voix haute » ; « X a buzzé » (CA-9) : le même bandeau, sans pied (décision #115).
// Le titre est celui de l'écran d'ouverture retenu (aucun, avant tout `question_open`).
ScreenModel YourTurn(const std::string &title = "")
{
    return StatusBannerScreen{"", "À toi !", title, "Réponds à voix haute"};
}

ScreenModel WhoBuzzed(const std::string &name, const std::string &title = "")
{
    return StatusBannerScreen{name, " a buzzé", title, ""};
}
}

TEST(LcdRendererTest, AuthSuccessMessageShowsTheWaitForTheGameMasterOnScreen)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock}})).Times(1);

    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));
}

// US-FW-013 CA-6 : l'`auth_success` d'une connexion ou d'une reconnexion efface les propositions retenues par le rendu (celui qui répond à un `auth_refresh` n'arrive pas jusqu'ici :
// `ConnectionEventHandler` le retient, US-FW-007 CA-6).
TEST(LcdRendererTest, AuthSuccessErasesTheRetainedZones)
{
    testing::NiceMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::StrictMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(retainedZonesEraser, EraseRetainedZones()).Times(1);

    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));
}

// US-FW-013 CA-6 : chaque `question_open` rendu efface les propositions retenues, celles de la question d'avant.
TEST(LcdRendererTest, QuestionOpenErasesTheRetainedZones)
{
    testing::NiceMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::StrictMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(retainedZonesEraser, EraseRetainedZones()).Times(1);

    lcdRenderer.Apply(HubMessage{"question_open"}.WithTitle("Quelle est la capitale du Portugal ?"));
}

// US-FW-013 CA-6 (décision #212) : chaque `question_title` rendu efface les propositions retenues, celles de la question d'avant ; une `question_choices` manquante
// ne laisse donc plus les propositions d'avant sous le résultat MCQ suivant.
TEST(LcdRendererTest, QuestionTitleErasesTheRetainedZones)
{
    testing::NiceMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::StrictMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(retainedZonesEraser, EraseRetainedZones()).Times(1);

    lcdRenderer.Apply(HubMessage{"question_title"}.WithQuestionIndex(2).WithTitle("Quel fleuve traverse Lisbonne ?"));
}

// Né vert (contrat, US-FW-013 CA-6, décision #212) : un `question_title` ignoré (sans numéro de question) n'efface pas les propositions retenues ; seul le titre rendu les efface.
TEST(LcdRendererTest, IgnoredQuestionTitleKeepsTheRetainedZones)
{
    testing::NiceMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::StrictMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    lcdRenderer.Apply(HubMessage{"question_title"}.WithTitle("Quel fleuve traverse Lisbonne ?"));
}

// Né vert (contrat, US-FW-013 CA-6) : hors `auth_success`, `question_open` et `question_title` rendus, aucun message n'efface les propositions retenues ; le résultat les lit, l'accusé et `question_choices` les gardent ou les remplacent (`RetainingScreen`).
class MessageThatKeepsTheRetainedZonesTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(MessageThatKeepsTheRetainedZonesTest, DoesNotEraseThem)
{
    testing::NiceMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::StrictMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    lcdRenderer.Apply(HubMessage{GetParam()}.WithCorrectAnswer("B").WithChoices({"Paris", "Lyon", "Nice", "Lille"}).WithQuestionIndex(2).WithTitle("Quel fleuve ?").WithBuzzerUsername("Alice"));
}

INSTANTIATE_TEST_SUITE_P(
    EveryOtherMessage,
    MessageThatKeepsTheRetainedZonesTest,
    ::testing::Values("question_choices", "answer_received", "question_result", "timer_end", "timer_tick", "game_resumed", "buzz_accepted", "buzz_locked", "buzz_unlocked",
                      "buzz_invalidated", "game_completed"));

TEST(LcdRendererTest, GameResumedMessageShowsTheWaitForAQuestionOnScreenUnderTheTopBarOfTheAuthSuccess)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{WaitingScreen{"Partie en cours", "En attente d’une question", WaitingSymbol::Kind::Play}})).Times(1);

    lcdRenderer.Apply(HubMessage{"game_resumed"});
}

using FixedTextCase = std::pair<std::string, ColoredText>;

class MessageWithFixedTextTest : public ::testing::TestWithParam<FixedTextCase>
{
};

TEST_P(MessageWithFixedTextTest, ShowsItsFixedTextOnScreen)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, ScreenModel{TextScreen{GetParam().second}})).Times(1);

    lcdRenderer.Apply(HubMessage{GetParam().first});
}

INSTANTIATE_TEST_SUITE_P(
    MessagesWithAFixedText,
    MessageWithFixedTextTest,
    ::testing::Values(
        FixedTextCase{"buzz_invalidated", ExpectedTexts::Elimination()}));

TEST(LcdRendererBuzzAcceptedTest, ShowsTheBannerOfYourTurnWithoutTitleWhenNoQuestionWasRetained)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, YourTurn())).Times(1);

    lcdRenderer.Apply(HubMessage{"buzz_accepted"});
}

TEST(LcdRendererTimerEndTest, ShowsTooLateWhenAQuestionIsArmed)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(true));
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, ScreenModel{TimeUpScreen{"Question"}})).Times(1);

    lcdRenderer.Apply(HubMessage{"timer_end"});
}

// L'en-tête de « Trop tard » (US-FW-011 CA-9, US-FW-012 CA-7 et CA-12, décision #128 Q3) : `timer_end` ne porte aucun champ, le rendu retient l'en-tête de la dernière question affichée, de quelque type qu'elle soit :
// jamais le numéro d'une question d'avant d'un autre type.
class LcdRendererTimeUpHeaderTest : public testing::Test
{
protected:
    testing::NiceMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    void SetUp() override
    {
        ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(true));
    }

    void ExpectTimeUpUnder(const std::string &header)
    {
        EXPECT_CALL(mockScreen, Display(testing::_, ScreenModel{TimeUpScreen{header}})).Times(1);
        lcdRenderer.Apply(HubMessage{"timer_end"});
    }
};

TEST_F(LcdRendererTimeUpHeaderTest, ASpeedQuestionGivesItsNumber)
{
    lcdRenderer.Apply(HubMessage{"question_open"}.WithQuestionIndex(4).WithTitle("Quelle est la capitale du Portugal ?"));

    ExpectTimeUpUnder("Question 5");
}

TEST_F(LcdRendererTimeUpHeaderTest, AnMcqQuestionGivesTheNumberOfItsTitle)
{
    lcdRenderer.Apply(HubMessage{"question_title"}.WithQuestionIndex(2).WithTitle("Quel fleuve traverse Lisbonne ?"));

    ExpectTimeUpUnder("Question 3");
}

TEST_F(LcdRendererTimeUpHeaderTest, AnMcqQuestionGivesTheNumberOfItsChoices)
{
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(false)); // un buzzer déjà armé ignore les propositions (US-FW-011 CA-6)
    lcdRenderer.Apply(HubMessage{"question_choices"}.WithQuestionIndex(2).WithChoices({"Paris", "Lyon", "Nice", "Lille"}));
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(true));

    ExpectTimeUpUnder("Question 3");
}

TEST_F(LcdRendererTimeUpHeaderTest, TheNumberOfTheLatestQuestionReplacesTheOneBefore)
{
    lcdRenderer.Apply(HubMessage{"question_open"}.WithQuestionIndex(4).WithTitle("Quelle est la capitale du Portugal ?"));
    lcdRenderer.Apply(HubMessage{"question_title"}.WithQuestionIndex(5).WithTitle("Quel fleuve traverse Lisbonne ?"));

    ExpectTimeUpUnder("Question 6");
}

TEST_F(LcdRendererTimeUpHeaderTest, AnMcqQuestionWithoutNumberAfterASpeedQuestionGivesQuestionAlone)
{
    lcdRenderer.Apply(HubMessage{"question_open"}.WithQuestionIndex(4).WithTitle("Quelle est la capitale du Portugal ?"));
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(false));
    lcdRenderer.Apply(HubMessage{"question_choices"}.WithChoices({"Paris", "Lyon", "Nice", "Lille"}));
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(true));

    ExpectTimeUpUnder("Question");
}

TEST_F(LcdRendererTimeUpHeaderTest, ASpeedQuestionWithoutNumberAfterAnMcqQuestionGivesQuestionAlone)
{
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(false));
    lcdRenderer.Apply(HubMessage{"question_choices"}.WithQuestionIndex(2).WithChoices({"Paris", "Lyon", "Nice", "Lille"}));
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(true));
    lcdRenderer.Apply(HubMessage{"question_open"}.WithTitle("Quelle est la capitale du Portugal ?"));

    ExpectTimeUpUnder("Question");
}

TEST_F(LcdRendererTimeUpHeaderTest, AnAuthSuccessForgetsTheRetainedHeader)
{
    lcdRenderer.Apply(HubMessage{"question_open"}.WithQuestionIndex(4).WithTitle("Quelle est la capitale du Portugal ?"));
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));

    ExpectTimeUpUnder("Question");
}

// Un message ignoré ne touche pas l'en-tête retenu : un `question_choices` reçu par un buzzer déjà armé (US-FW-011 CA-6) laisse l'écran, donc le numéro, d'avant.
TEST_F(LcdRendererTimeUpHeaderTest, AnIgnoredQuestionChoicesKeepsTheRetainedHeader)
{
    lcdRenderer.Apply(HubMessage{"question_title"}.WithQuestionIndex(2).WithTitle("Quel fleuve traverse Lisbonne ?"));
    lcdRenderer.Apply(HubMessage{"question_choices"}.WithQuestionIndex(7).WithChoices({"Paris", "Lyon", "Nice", "Lille"}));

    ExpectTimeUpUnder("Question 3");
}

TEST(LcdRendererTimerEndTest, LeavesTheScreenUnchangedWhenNoQuestionIsArmed)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(false));
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(0);

    lcdRenderer.Apply(HubMessage{"timer_end"});
}

using TimerTickCase = std::tuple<bool, int>;

class TimerTickTest : public ::testing::TestWithParam<TimerTickCase>
{
};

TEST_P(TimerTickTest, AdjustsTheCountdownAndLeavesTheScreenUnchanged)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(std::get<0>(GetParam())));
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(countdownAdjuster, AdjustCountdown(std::get<1>(GetParam()))).Times(1);

    lcdRenderer.Apply(HubMessage{"timer_tick"}.WithRemainingSeconds(std::get<1>(GetParam())));
}

INSTANTIATE_TEST_SUITE_P(
    ArmedOrNotWithRemainingSeconds,
    TimerTickTest,
    ::testing::Combine(
        ::testing::Bool(),
        ::testing::Values(25, 5, 0)));

TEST(LcdRendererTimerTickTest, LeavesTheScreenAndTheCountdownUnchangedWithoutRemainingSeconds)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(0);
    EXPECT_CALL(countdownAdjuster, AdjustCountdown(testing::_)).Times(0);

    lcdRenderer.Apply(HubMessage{"timer_tick"});
}

// Le rejeu d'une question porte aussi `remaining_seconds` (US-FW-015 CA-7) : il part avec l'écran, ce n'est pas un recalage.
TEST(LcdRendererTimerTickTest, AReplayedQuestionIsNotAnAdjustment)
{
    testing::NiceMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    EXPECT_CALL(countdownAdjuster, AdjustCountdown(testing::_)).Times(0);

    lcdRenderer.Apply(HubMessage{"question_choices"}.WithChoices({"un", "deux", "trois", "quatre"}).WithRemainingSeconds(10));
}

using BuzzLockedCase = std::pair<std::string, std::string>;

class BuzzLockedTest : public ::testing::TestWithParam<BuzzLockedCase>
{
};

TEST_P(BuzzLockedTest, ShowsWhoBuzzedFirstOnScreen)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, WhoBuzzed(GetParam().second))).Times(1);

    lcdRenderer.Apply(HubMessage{"buzz_locked"}.WithBuzzerUsername(GetParam().first));
}

INSTANTIATE_TEST_SUITE_P(
    BuzzerUsernames,
    BuzzLockedTest,
    ::testing::Values(
        BuzzLockedCase{"Alice", "Alice"},
        BuzzLockedCase{"Bob", "Bob"}));

TEST(LcdRendererBuzzLockedTest, LeavesTheScreenUnchangedWithoutBuzzerUsername)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(0);

    lcdRenderer.Apply(HubMessage{"buzz_locked"});
}

using QuestionOpenCase = std::pair<std::string, std::string>;

class QuestionOpenTest : public ::testing::TestWithParam<QuestionOpenCase>
{
};

TEST_P(QuestionOpenTest, ShowsTheOpeningScreenWithTheQuestionNumberAndTheTitle)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, ScreenModel{SpeedOpeningScreen{"Question 3", GetParam().second, "Appuie sur le bouton rouge"}})).Times(1);

    lcdRenderer.Apply(HubMessage{"question_open"}.WithQuestionIndex(2).WithTitle(GetParam().first));
}

INSTANTIATE_TEST_SUITE_P(
    QuestionTitles,
    QuestionOpenTest,
    ::testing::Values(
        QuestionOpenCase{"Quelle est la capitale du Portugal ?", "Quelle est la capitale du Portugal ?"},
        QuestionOpenCase{"Qui a buzzé le premier hier soir ?", "Qui a buzzé le premier hier soir ?"}));

// Un `question_open` sans titre ni numéro exploitables est quand même une ouverture : le buzzer est armé, le joueur doit voir le bouton rouge (US-FW-012 CA-2).
TEST(LcdRendererQuestionOpenTest, ShowsTheOpeningScreenWithAnEmptyTitleAndNoNumberWithoutThem)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, ScreenModel{SpeedOpeningScreen{"Question", "", "Appuie sur le bouton rouge"}})).Times(1);

    lcdRenderer.Apply(HubMessage{"question_open"});
}

TEST(LcdRendererQuestionTitleTest, ShowsTheQuestionNumberAndTitleOnScreen)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, ScreenModel{QuestionTitleScreen{"Question 3", "Quel fleuve traverse Lisbonne ?"}})).Times(1);

    lcdRenderer.Apply(HubMessage{"question_title"}.WithQuestionIndex(2).WithTitle("Quel fleuve traverse Lisbonne ?"));
}

TEST(LcdRendererQuestionTitleTest, LeavesTheScreenUnchangedWithoutQuestionIndex)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(0);

    lcdRenderer.Apply(HubMessage{"question_title"}.WithTitle("Quel fleuve traverse Lisbonne ?"));
}

class MessageWithoutDisplayTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(MessageWithoutDisplayTest, LeavesTheScreenUnchanged)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(0);

    lcdRenderer.Apply(HubMessage{GetParam()});
}

INSTANTIATE_TEST_SUITE_P(
    MessagesLeavingTheScreenUnchanged,
    MessageWithoutDisplayTest,
    ::testing::Values("play_sound_url", "play_system_sound", "token_expiring_soon", "unknown_type"));

TEST(LcdRendererTest, QuestionChoicesShowsTheFourChoicesAsZonesOnScreen)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(false));
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, ScreenModel{ZonesScreen{std::vector<std::string>{"Paris", "Lyon", "Nice", "Lille"}, "Question"}})).Times(1);

    lcdRenderer.Apply(HubMessage{"question_choices"}.WithChoices({"Paris", "Lyon", "Nice", "Lille"}));
}

TEST(LcdRendererTest, QuestionChoicesLeavesTheScreenUnchangedWhenAQuestionIsAlreadyArmed)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(true));
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    lcdRenderer.Apply(HubMessage{"question_choices"}.WithChoices({"Paris", "Lyon", "Nice", "Lille"}));
}

// `buzz_unlocked` n'est rendu que par un buzzer Inerte (US-FW-002 CA-2, US-FW-012 CA-13).
TEST(ArmingOpeningMessageTest, LeavesTheScreenUnchangedWhenAQuestionIsAlreadyArmed)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(true));
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    lcdRenderer.Apply(HubMessage{"buzz_unlocked"});
}

TEST(ArmingOpeningMessageTest, ShowsTheOpeningScreenWhenNoQuestionIsArmed)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(false));
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, ScreenModel{SpeedOpeningScreen{"Question", "", "Appuie sur le bouton rouge"}})).Times(1);

    lcdRenderer.Apply(HubMessage{"buzz_unlocked"});
}

// Le titre et le numéro du dernier `question_open` rendu sont retenus : `buzz_unlocked` ne les porte pas, l'écran d'ouverture revient (US-FW-012 CA-7, CA-11).
class RetainedQuestionTest : public ::testing::Test
{
protected:
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    const SpeedOpeningScreen opening{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge"};
    const SpeedOpeningScreen emptyOpening{"Question", "", "Appuie sur le bouton rouge"};

    void SetUp() override
    {
        ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(false));
        EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(testing::AnyNumber());
    }

    void ExpectNext(const SpeedOpeningScreen &screen)
    {
        testing::Mock::VerifyAndClearExpectations(&mockScreen);
        EXPECT_CALL(mockScreen, Display(testing::_, ScreenModel{screen})).Times(1);
    }

    void ExpectNext(const ScreenModel &screen)
    {
        testing::Mock::VerifyAndClearExpectations(&mockScreen);
        EXPECT_CALL(mockScreen, Display(testing::_, screen)).Times(1);
    }

    void ApplyTheQuestionOpen()
    {
        lcdRenderer.Apply(HubMessage{"question_open"}.WithQuestionIndex(2).WithTitle("Quel est le plus long fleuve de France ?"));
    }
};

TEST_F(RetainedQuestionTest, ABuzzUnlockedBringsBackTheTitleAndTheNumberOfTheLastQuestionOpen)
{
    ApplyTheQuestionOpen();
    ExpectNext(opening);

    lcdRenderer.Apply(HubMessage{"buzz_unlocked"});
}

// Le chrono de l'écran d'ouverture (US-FW-012 CA-3, CA-11, CA-9, décision #246) : parti de `time_limit` à `question_open`, il repart de `remaining_seconds` à `buzz_unlocked`,
// sur le total de la question ; « X a buzzé » montre le `remaining_seconds` de `buzz_locked`, tenu, sur le même total.
TEST_F(RetainedQuestionTest, TheOpeningCountsDownFromTheTimeLimitAndABuzzUnlockedRestartsItFromTheRemainingSeconds)
{
    testing::Mock::VerifyAndClearExpectations(&mockScreen);
    EXPECT_CALL(mockScreen, Display(testing::_, ScreenModel{SpeedOpeningScreen{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge", Countdown{30, 30}}})).Times(1);
    lcdRenderer.Apply(HubMessage{"question_open"}.WithQuestionIndex(2).WithTitle("Quel est le plus long fleuve de France ?").WithTimeLimit(30));
    ExpectNext(SpeedOpeningScreen{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge", Countdown{12, 30}});

    lcdRenderer.Apply(HubMessage{"buzz_unlocked"}.WithRemainingSeconds(12));
}

TEST_F(RetainedQuestionTest, WhoBuzzedShowsTheRemainingSecondsOfTheBuzzLockedOnTheTotalOfTheQuestionOpen)
{
    lcdRenderer.Apply(HubMessage{"question_open"}.WithQuestionIndex(2).WithTitle("Quel est le plus long fleuve de France ?").WithTimeLimit(30));
    ExpectNext(StatusBannerScreen{"Julien", " a buzzé", "Quel est le plus long fleuve de France ?", "", Countdown{14, 30}});

    lcdRenderer.Apply(HubMessage{"buzz_locked"}.WithParticipantName("Julien").WithRemainingSeconds(14));
}

TEST_F(RetainedQuestionTest, YourTurnShowsTheRemainingSecondsOfTheBuzzAcceptedOnTheTotalOfTheQuestionOpen)
{
    lcdRenderer.Apply(HubMessage{"question_open"}.WithQuestionIndex(2).WithTitle("Quel est le plus long fleuve de France ?").WithTimeLimit(30));
    ExpectNext(StatusBannerScreen{"", "À toi !", "Quel est le plus long fleuve de France ?", "Réponds à voix haute", Countdown{13, 30}});

    lcdRenderer.Apply(HubMessage{"buzz_accepted"}.WithRemainingSeconds(13));
}

// La reconnexion en pleine question (US-FW-015 CA-7) : `question_open` rejoué avec `remaining_seconds` et `time_limit`.
TEST_F(RetainedQuestionTest, AReplayedQuestionOpenStartsFromTheRemainingSecondsOnTheTimeLimit)
{
    ExpectNext(SpeedOpeningScreen{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge", Countdown{10, 30}});

    lcdRenderer.Apply(HubMessage{"question_open"}.WithQuestionIndex(2).WithTitle("Quel est le plus long fleuve de France ?").WithTimeLimit(30).WithRemainingSeconds(10));
}

TEST_F(RetainedQuestionTest, TheLastQuestionOpenReplacesTheOneBefore)
{
    ApplyTheQuestionOpen();
    lcdRenderer.Apply(HubMessage{"question_open"}.WithQuestionIndex(3).WithTitle("Quelle est la capitale du Portugal ?"));
    ExpectNext(SpeedOpeningScreen{"Question 4", "Quelle est la capitale du Portugal ?", "Appuie sur le bouton rouge"});

    lcdRenderer.Apply(HubMessage{"buzz_unlocked"});
}

TEST_F(RetainedQuestionTest, ABuzzUnlockedDoesNotForgetTheQuestionItBringsBack)
{
    ApplyTheQuestionOpen();
    lcdRenderer.Apply(HubMessage{"buzz_unlocked"});
    ExpectNext(opening);

    lcdRenderer.Apply(HubMessage{"buzz_unlocked"});
}

// Le bandeau d'état reprend le titre retenu (US-FW-012 CA-8, CA-9, décision #115).
TEST_F(RetainedQuestionTest, YourTurnCarriesTheTitleOfTheLastQuestionOpen)
{
    ApplyTheQuestionOpen();
    ExpectNext(YourTurn("Quel est le plus long fleuve de France ?"));

    lcdRenderer.Apply(HubMessage{"buzz_accepted"});
}

TEST_F(RetainedQuestionTest, WhoBuzzedCarriesTheTitleOfTheLastQuestionOpen)
{
    ApplyTheQuestionOpen();
    ExpectNext(WhoBuzzed("Julien", "Quel est le plus long fleuve de France ?"));

    lcdRenderer.Apply(HubMessage{"buzz_locked"}.WithParticipantName("Julien"));
}

// Nés verts (contrat, US-FW-012 CA-11, décision #115) : ni « À toi ! » ni « X a buzzé » ne remplacent l'écran d'ouverture retenu, un `buzz_unlocked` qui suit redonne
// le titre et le numéro de la question, pas ceux du bandeau.
TEST_F(RetainedQuestionTest, YourTurnDoesNotReplaceTheQuestionThatABuzzUnlockedBringsBack)
{
    ApplyTheQuestionOpen();
    lcdRenderer.Apply(HubMessage{"buzz_accepted"});
    ExpectNext(opening);

    lcdRenderer.Apply(HubMessage{"buzz_unlocked"});
}

TEST_F(RetainedQuestionTest, WhoBuzzedDoesNotReplaceTheQuestionThatABuzzUnlockedBringsBack)
{
    ApplyTheQuestionOpen();
    lcdRenderer.Apply(HubMessage{"buzz_locked"}.WithParticipantName("Julien"));
    ExpectNext(opening);

    lcdRenderer.Apply(HubMessage{"buzz_unlocked"});
}

TEST_F(RetainedQuestionTest, AnAuthSuccessForgetsTheQuestion)
{
    ApplyTheQuestionOpen();
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));
    ExpectNext(emptyOpening);

    lcdRenderer.Apply(HubMessage{"buzz_unlocked"});
}

TEST_F(RetainedQuestionTest, AQuestionOpenWithoutTitleReplacesTheQuestionBeforeWithAnEmptyOne)
{
    ApplyTheQuestionOpen();
    lcdRenderer.Apply(HubMessage{"question_open"});
    ExpectNext(emptyOpening);

    lcdRenderer.Apply(HubMessage{"buzz_unlocked"});
}

// `question_open` est rendu même par un buzzer armé : il le remet à zéro (US-FW-012 CA-13, décision #101).
class QuestionOpenRenderingTest : public ::testing::TestWithParam<bool>
{
};

TEST_P(QuestionOpenRenderingTest, ShowsTheOpeningScreenWhetherOrNotAQuestionIsArmed)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(GetParam()));
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, ScreenModel{SpeedOpeningScreen{"Question", "Quelle est la capitale du Portugal ?", "Appuie sur le bouton rouge"}})).Times(1);

    lcdRenderer.Apply(HubMessage{"question_open"}.WithTitle("Quelle est la capitale du Portugal ?"));
}

INSTANTIATE_TEST_SUITE_P(
    ArmedOrNot,
    QuestionOpenRenderingTest,
    ::testing::Values(false, true));

// `game_completed` est rendu dans tous les modes sauf Éliminé, buzzer armé ou non (US-FW-018 CA-6) : le podium remplace l'écran, sous le bandeau
// du haut de l'`auth_success` (nom retenu, US-FW-018 CA-2). Un classement inexploitable ne change pas l'écran.
class GameCompletedRenderingTest : public ::testing::TestWithParam<bool>
{
};

TEST_P(GameCompletedRenderingTest, ShowsThePodiumUnderTheTopBarWhetherOrNotAQuestionIsArmed)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(GetParam()));
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock}}));
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));

    const ScreenModel podium = PodiumScreen{"Classement final", {{1, "Camille", 195}, {2, "Louis", 120}}};
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), podium)).Times(1);

    lcdRenderer.Apply(HubMessage{"game_completed"}.WithRanking({{1, "Camille", 195, 42000}, {2, "Louis", 120, 51000}}));
}

INSTANTIATE_TEST_SUITE_P(
    ArmedOrNot,
    GameCompletedRenderingTest,
    ::testing::Values(false, true));

TEST(LcdRendererTest, GameCompletedWithoutUsableRankingLeavesTheScreenUnchanged)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    lcdRenderer.Apply(HubMessage{"game_completed"});
}

// `intermediate_ranking` (US-FW-017 CA-2, CA-4) : le classement remplace l'écran d'un buzzer Inerte, sous le bandeau du haut de l'`auth_success` ; le buzzer se reconnaît par l'`username` de cette `auth_success`,
// retenu dans le bandeau du haut, comparé au `buzzer_username` des lignes.
TEST(LcdRendererIntermediateRankingTest, ShowsTheRankingWithTheRowOfTheBuzzerRecognizedByTheUsernameOfTheLastAuthSuccess)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_05"), testing::_));
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_05"));

    const ScreenModel ranking = RankingScreen{"Classement provisoire", {{1, "Alice", 50}, {2, "Bob", 40}, {3, "Chloé", 30}}, RankingRow{5, "Emma", 10}};
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_05"), ranking)).Times(1);

    lcdRenderer.Apply(HubMessage{"intermediate_ranking"}.WithRanking(
        {{1, "Alice", 50, 1, "quiz_buzzer_01"}, {2, "Bob", 40, 1, "quiz_buzzer_02"}, {3, "Chloé", 30, 1, "quiz_buzzer_03"}, {4, "David", 20, 1, std::nullopt}, {5, "Emma", 10, 1, "quiz_buzzer_05"}}));
}

namespace
{
const HubMessage RankingOfFiveWithTheBuzzerFifth = HubMessage{"intermediate_ranking"}.WithRanking(
    {{1, "Alice", 50, 1, "quiz_buzzer_01"}, {2, "Bob", 40, 1, "quiz_buzzer_02"}, {3, "Chloé", 30, 1, "quiz_buzzer_03"}, {4, "David", 20, 1, std::nullopt}, {5, "Emma", 10, 1, "quiz_buzzer_05"}});
}

class LcdRendererIntermediateRankingFixture : public ::testing::Test
{
protected:
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    void SetUp() override
    {
        EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_05"), testing::_)).Times(testing::AnyNumber());
        lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_05"));
        testing::Mock::VerifyAndClearExpectations(&mockScreen);
    }
};

// Né vert (contrat, US-FW-017 CA-5) : un buzzer armé ignore le classement en entier, l'état armé est lu avant le message. Mutant tué : l'état armé remplacé par « non armé » dans `LcdRenderer`.
TEST_F(LcdRendererIntermediateRankingFixture, AnArmedBuzzerDoesNotDisplayIt)
{
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(true));
    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(0);

    lcdRenderer.Apply(RankingOfFiveWithTheBuzzerFifth);
}

// Né vert (contrat, US-FW-017 CA-2) : un buzzer Inerte parce qu'invalidé pour la question, ou qui a buzzé, voit son écran remplacé par le classement.
// Mutant tué : l'écran d'élimination protégé contre tout message (la garde de `buzz_locked` et `buzz_unlocked` étendue à tous les types).
TEST_F(LcdRendererIntermediateRankingFixture, AnInvalidatedBuzzerDisplaysIt)
{
    ON_CALL(armedModeReader, IsInvalidated()).WillByDefault(testing::Return(true));
    EXPECT_CALL(mockScreen, Display(testing::_, testing::An<const ScreenModel &>())).Times(1);

    lcdRenderer.Apply(RankingOfFiveWithTheBuzzerFifth);
}

// Né vert (contrat, US-FW-017 CA-6) : le classement reste à l'écran. `timer_tick` et `timer_end` d'un buzzer Inerte ne le remplacent pas ; le premier message qui produit un écran (une question) le remplace.
TEST_F(LcdRendererIntermediateRankingFixture, StaysUntilTheNextScreenProducingMessage)
{
    EXPECT_CALL(mockScreen, Display(testing::_, testing::An<const ScreenModel &>())).Times(1);
    lcdRenderer.Apply(RankingOfFiveWithTheBuzzerFifth);

    lcdRenderer.Apply(HubMessage{"timer_tick"}.WithRemainingSeconds(10));
    lcdRenderer.Apply(HubMessage{"timer_end"});
    testing::Mock::VerifyAndClearExpectations(&mockScreen);

    EXPECT_CALL(mockScreen, Display(testing::_, ScreenModel{QuestionTitleScreen{"Question 1", "Quel fleuve traverse Lisbonne ?"}})).Times(1);
    lcdRenderer.Apply(HubMessage{"question_title"}.WithQuestionIndex(0).WithTitle("Quel fleuve traverse Lisbonne ?"));
}

TEST(LcdRendererTest, McqQuestionResultShowsTheOneLineHeaderWithTheCorrectZoneHighlighted)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, ScreenModel{MarkedZonesScreen{ExpectedTexts::McqResultHeader("B", "B"), {}, 1, 1, ExpectedTexts::McqResultWithoutZones("B", "B")}})).Times(1);

    lcdRenderer.Apply(HubMessage{"question_result"}.WithCorrectAnswer("B").WithPlayerAnswer("B"));
}

TEST(LcdRendererTest, McqQuestionResultWithoutPlayerAnswerShowsTheCorrectAnswerAloneInTheHeader)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, ScreenModel{MarkedZonesScreen{ExpectedTexts::McqResultHeader("A"), {}, 0, std::nullopt, ExpectedTexts::McqResultWithoutZones("A")}})).Times(1);

    lcdRenderer.Apply(HubMessage{"question_result"}.WithCorrectAnswer("A"));
}

TEST(LcdRendererTest, SpeedQuestionResultShowsTheValidatedBannerAndTheExpectedAnswerWithoutHighlightingAZone)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, ScreenModel{SpeedResultScreen{"Validé", "Bonne réponse", "Paris", SpeedVerdict::Validated}})).Times(1);

    lcdRenderer.Apply(HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(true));
}

// L'état « ce buzzer a buzzé » (US-FW-012 CA-7), partagé avec `ScreenLocalFeedback` : un résultat SPEED qui n'est pas correct le lit (US-FW-013 CA-8, CA-9).
class SpeedResultVerdictTest : public ::testing::Test
{
protected:
    testing::NiceMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    const HubMessage notCorrectSpeedResult = HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(false);
};

TEST_F(SpeedResultVerdictTest, ANotCorrectResultShowsRateWhenTheBuzzerBuzzed)
{
    buzzedState.MarkBuzzed();

    EXPECT_CALL(mockScreen, Display(testing::_, ScreenModel{SpeedResultScreen{"Raté", "Bonne réponse", "Paris", SpeedVerdict::Missed}})).Times(1);

    lcdRenderer.Apply(notCorrectSpeedResult);
}

TEST_F(SpeedResultVerdictTest, ANotCorrectResultShowsQuestionTermineeWhenTheBuzzerDidNotBuzz)
{
    EXPECT_CALL(mockScreen, Display(testing::_, ScreenModel{SpeedResultScreen{"Question terminée", "Bonne réponse", "Paris", SpeedVerdict::Over}})).Times(1);

    lcdRenderer.Apply(notCorrectSpeedResult);
}

TEST_F(SpeedResultVerdictTest, ARenderedQuestionOpenForgetsThatTheBuzzerBuzzed)
{
    buzzedState.MarkBuzzed();
    lcdRenderer.Apply(HubMessage{"question_open"}.WithTitle("Quel est le plus long fleuve ?"));

    EXPECT_CALL(mockScreen, Display(testing::_, ScreenModel{SpeedResultScreen{"Question terminée", "Bonne réponse", "Paris", SpeedVerdict::Over}})).Times(1);

    lcdRenderer.Apply(notCorrectSpeedResult);
}

TEST_F(SpeedResultVerdictTest, AnAuthSuccessForgetsThatTheBuzzerBuzzed)
{
    buzzedState.MarkBuzzed();
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));

    EXPECT_CALL(mockScreen, Display(testing::_, ScreenModel{SpeedResultScreen{"Question terminée", "Bonne réponse", "Paris", SpeedVerdict::Over}})).Times(1);

    lcdRenderer.Apply(notCorrectSpeedResult);
}

// Un `question_open` sans titre est rendu comme les autres (US-FW-012 CA-2) : il ouvre une question, le buzzer n'y a pas buzzé.
TEST_F(SpeedResultVerdictTest, AQuestionOpenWithoutTitleIsRenderedAndForgetsThatTheBuzzerBuzzed)
{
    buzzedState.MarkBuzzed();
    lcdRenderer.Apply(HubMessage{"question_open"});

    EXPECT_CALL(mockScreen, Display(testing::_, ScreenModel{SpeedResultScreen{"Question terminée", "Bonne réponse", "Paris", SpeedVerdict::Over}})).Times(1);

    lcdRenderer.Apply(notCorrectSpeedResult);
}

// Un buzzer invalidé pour la question garde son écran d'élimination (US-FW-012 CA-10, CA-17, décision #112) : le drapeau est celui de `BuzzerBehavior`, lu par le rendu.
class InvalidatedBuzzerRenderingTest : public ::testing::Test
{
protected:
    testing::NiceMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    void SetUp() override
    {
        ON_CALL(armedModeReader, IsInvalidated()).WillByDefault(testing::Return(true));
    }
};

TEST_F(InvalidatedBuzzerRenderingTest, BuzzLockedLeavesTheEliminationScreen)
{
    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(0);

    lcdRenderer.Apply(HubMessage{"buzz_locked"}.WithBuzzerUsername("quiz_buzzer_02").WithParticipantName("Julien"));
}

TEST_F(InvalidatedBuzzerRenderingTest, BuzzUnlockedLeavesTheEliminationScreen)
{
    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(0);

    lcdRenderer.Apply(HubMessage{"buzz_unlocked"});
}

// Nés verts (contrat, US-FW-012 CA-17) : le drapeau ne garde que `buzz_locked` et `buzz_unlocked` ; tout autre message est rendu normalement, un `timer_end`
// laisse l'écran parce que l'invalidé est Inerte (CA-12), et un buzzer non invalidé rend « X a buzzé » (CA-9).
namespace lcd_renderer_test
{
struct StillRenderedCase
{
    HubMessage message;
    ScreenModel screen;
};
}

using lcd_renderer_test::StillRenderedCase;

class MessageStillRenderedByAnInvalidatedBuzzerTest : public InvalidatedBuzzerRenderingTest, public ::testing::WithParamInterface<StillRenderedCase>
{
};

TEST_P(MessageStillRenderedByAnInvalidatedBuzzerTest, IsShownOnScreen)
{
    buzzedState.MarkBuzzed();

    EXPECT_CALL(mockScreen, Display(testing::_, GetParam().screen)).Times(1);

    lcdRenderer.Apply(GetParam().message);
}

INSTANTIATE_TEST_SUITE_P(
    EveryMessageButBuzzLockedAndBuzzUnlocked,
    MessageStillRenderedByAnInvalidatedBuzzerTest,
    ::testing::Values(
        StillRenderedCase{HubMessage{"buzz_invalidated"}, ScreenModel{TextScreen{ExpectedTexts::Elimination()}}},
        StillRenderedCase{HubMessage{"buzz_accepted"}, YourTurn()},
        StillRenderedCase{HubMessage{"question_open"}.WithTitle("Quel est le plus long fleuve ?"), ScreenModel{SpeedOpeningScreen{"Question", "Quel est le plus long fleuve ?", "Appuie sur le bouton rouge"}}},
        StillRenderedCase{HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"), ScreenModel{WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock}}},
        StillRenderedCase{HubMessage{"question_result"}.WithCorrectAnswer("La Loire").WithCorrect(false), ScreenModel{SpeedResultScreen{"Raté", "Bonne réponse", "La Loire", SpeedVerdict::Missed}}},
        StillRenderedCase{HubMessage{"question_title"}.WithQuestionIndex(2).WithTitle("Capitales"), ScreenModel{QuestionTitleScreen{"Question 3", "Capitales"}}},
        StillRenderedCase{HubMessage{"question_choices"}.WithChoices({"Paris", "Lyon", "Nice", "Lille"}).WithQuestionIndex(2),
                          ScreenModel{ZonesScreen{{"Paris", "Lyon", "Nice", "Lille"}, "Question 3"}}},
        StillRenderedCase{HubMessage{"game_completed"}.WithRanking({{1, "Camille", 195, 1200}}), ScreenModel{PodiumScreen{"Classement final", {{1, "Camille", 195}}}}}));

TEST_F(InvalidatedBuzzerRenderingTest, TimerEndLeavesTheEliminationScreenBecauseTheBuzzerIsInert)
{
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(false));
    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(0);

    lcdRenderer.Apply(HubMessage{"timer_end"});
}

TEST(NotInvalidatedBuzzerRenderingTest, BuzzLockedShowsTheParticipantWhoBuzzed)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    ON_CALL(armedModeReader, IsInvalidated()).WillByDefault(testing::Return(false));
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, WhoBuzzed("Julien"))).Times(1);

    lcdRenderer.Apply(HubMessage{"buzz_locked"}.WithBuzzerUsername("quiz_buzzer_02").WithParticipantName("Julien"));
}

class MessageThatKeepsTheBuzzedStateTest : public SpeedResultVerdictTest, public ::testing::WithParamInterface<std::string>
{
};

TEST_P(MessageThatKeepsTheBuzzedStateTest, KeepsThatTheBuzzerBuzzed)
{
    buzzedState.MarkBuzzed();
    lcdRenderer.Apply(HubMessage{GetParam()});

    EXPECT_CALL(mockScreen, Display(testing::_, ScreenModel{SpeedResultScreen{"Raté", "Bonne réponse", "Paris", SpeedVerdict::Missed}})).Times(1);

    lcdRenderer.Apply(notCorrectSpeedResult);
}

INSTANTIATE_TEST_SUITE_P(
    EveryOtherMessage,
    MessageThatKeepsTheBuzzedStateTest,
    ::testing::Values("buzz_unlocked", "buzz_accepted", "buzz_locked", "buzz_invalidated", "timer_end", "timer_tick", "answer_received", "question_title",
                      "question_choices", "game_resumed", "game_completed"));

// Né vert (contrat, décision #212) : un `question_title` rendu efface les propositions retenues, mais pas l'état « a buzzé » (US-FW-012 CA-7) : seul `question_open` ou l'`auth_success`
// d'une connexion le remet à faux. La liste ci-dessus n'envoie qu'un `question_title` ignoré.
TEST_F(SpeedResultVerdictTest, ARenderedQuestionTitleKeepsThatTheBuzzerBuzzed)
{
    buzzedState.MarkBuzzed();
    lcdRenderer.Apply(HubMessage{"question_title"}.WithQuestionIndex(2).WithTitle("Quel fleuve traverse Lisbonne ?"));

    EXPECT_CALL(mockScreen, Display(testing::_, ScreenModel{SpeedResultScreen{"Raté", "Bonne réponse", "Paris", SpeedVerdict::Missed}})).Times(1);

    lcdRenderer.Apply(notCorrectSpeedResult);
}

TEST(LcdRendererTest, QuestionChoicesWithoutChoicesLeavesTheScreenUnchanged)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    lcdRenderer.Apply(HubMessage{"question_choices"});
}

TEST(LcdRendererTest, AnswerReceivedShowsItsTextAsTheHeaderOfTheKeptZones)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(InitTopBar, ScreenModel{MarkedZonesScreen{"Réponse enregistrée"}})).Times(1);

    lcdRenderer.Apply(HubMessage{"answer_received"});
}

// Hors de l'espace de noms anonyme : le paramètre d'un test paramétré est un champ d'une classe de gTest
// à liaison externe, et GCC avertit (-Wsubobject-linkage) quand ce champ a un type à liaison interne.
namespace lcd_renderer_test
{
struct ChangingScreenCase
{
    HubMessage message;
    ScreenModel screen;
    bool armed;
};
}

using lcd_renderer_test::ChangingScreenCase;

namespace
{
const std::vector<std::string> FourChoices = {"Paris", "Lyon", "Nice", "Lille"};
}

// Le bandeau reste visible, même nom, pour tout écran qui change (US-FW-009 CA-3) : un texte, des zones, une zone en évidence, un bandeau de texte.
class ChangingScreenKeepsTheTopBarTest : public ::testing::TestWithParam<ChangingScreenCase>
{
};

TEST_P(ChangingScreenKeepsTheTopBarTest, ShowsTheNameOfTheAuthSuccessInTheTopBar)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(GetParam().armed));
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), GetParam().screen)).Times(1);

    lcdRenderer.Apply(GetParam().message);
}

INSTANTIATE_TEST_SUITE_P(
    EveryKindOfScreen,
    ChangingScreenKeepsTheTopBarTest,
    ::testing::Values(
        ChangingScreenCase{HubMessage{"question_open"}.WithTitle("Quelle est la capitale du Portugal ?"), SpeedOpeningScreen{"Question", "Quelle est la capitale du Portugal ?", "Appuie sur le bouton rouge"}, false},
        ChangingScreenCase{HubMessage{"question_title"}.WithQuestionIndex(2).WithTitle("Quel fleuve ?"), QuestionTitleScreen{"Question 3", "Quel fleuve ?"}, false},
        ChangingScreenCase{HubMessage{"question_choices"}.WithChoices({"Paris", "Lyon", "Nice", "Lille"}), ZonesScreen{FourChoices, "Question"}, false},
        ChangingScreenCase{HubMessage{"answer_received"}, MarkedZonesScreen{"Réponse enregistrée"}, true},
        ChangingScreenCase{HubMessage{"question_result"}.WithCorrectAnswer("B").WithPlayerAnswer("B"), MarkedZonesScreen{ExpectedTexts::McqResultHeader("B", "B"), {}, 1, 1, ExpectedTexts::McqResultWithoutZones("B", "B")}, false},
        ChangingScreenCase{HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(true), SpeedResultScreen{"Validé", "Bonne réponse", "Paris", SpeedVerdict::Validated}, false},
        ChangingScreenCase{HubMessage{"buzz_accepted"}, StatusBannerScreen{"", "À toi !", "", "Réponds à voix haute"}, false},
        ChangingScreenCase{HubMessage{"buzz_locked"}.WithBuzzerUsername("Alice"), StatusBannerScreen{"Alice", " a buzzé", "", ""}, false},
        ChangingScreenCase{HubMessage{"buzz_invalidated"}, TextScreen{ExpectedTexts::Elimination()}, false},
        ChangingScreenCase{HubMessage{"buzz_unlocked"}, SpeedOpeningScreen{"Question", "", "Appuie sur le bouton rouge"}, false},
        ChangingScreenCase{HubMessage{"timer_end"}, TimeUpScreen{"Question"}, true}));

TEST(LcdRendererTopBarTest, TheNameOfALaterAuthSuccessReplacesThePreviousOneOnTheScreensThatFollow)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_02"));

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_02"), YourTurn())).Times(1);

    lcdRenderer.Apply(HubMessage{"buzz_accepted"});
}

TEST(LcdRendererTopBarTest, AnAuthSuccessWithoutUsernameLeavesTheTopBarVisibleWithAnEmptyNameOnTheScreensThatFollow)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));
    lcdRenderer.Apply(HubMessage{"auth_success"});

    EXPECT_CALL(mockScreen, Display(TopBar::ForPlayer(""), YourTurn())).Times(1);

    lcdRenderer.Apply(HubMessage{"buzz_accepted"});
}

TEST(LcdRendererTopBarTest, TheScreensThatFollowALossOfTheLinkKeepTheCutLinkUntilTheNextAuthSuccess)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));
    lcdRenderer.ShowLinkLost(1);

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01").WithLinkCut(), YourTurn())).Times(1);

    lcdRenderer.Apply(HubMessage{"buzz_accepted"});
}

TEST(LcdRendererTopBarTest, TheLossOfTheLinkIsSharedWithTheOtherUsersOfTheVisibleTopBar)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));

    lcdRenderer.ShowLinkLost(1);

    EXPECT_EQ(TopBar::ForAccount("quiz_buzzer_01").WithLinkCut(), visibleTopBar.Current());
}

TEST(LcdRendererTopBarTest, AMessageThatLeavesTheScreenUnchangedLeavesTheTopBarUntouched)
{
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(1);
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));

    lcdRenderer.Apply(HubMessage{"timer_tick"}.WithRemainingSeconds(25));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

TEST(LcdRendererOutOfGameTest, ShowsTheOutOfGameScreenWithTheLastKnownName)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01").WithLinkCut(), ScreenPresenter{}.ScreenForOutOfGame())).Times(1);

    lcdRenderer.ShowOutOfGame();
}

TEST(LcdRendererOutOfGameTest, KeepsTheNameOfTheLastAuthSuccessAfterOtherMessages)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));
    lcdRenderer.Apply(HubMessage{"buzz_accepted"});
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_02"));
    lcdRenderer.Apply(HubMessage{"buzz_accepted"});

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_02").WithLinkCut(), ScreenPresenter{}.ScreenForOutOfGame())).Times(1);

    lcdRenderer.ShowOutOfGame();
}

TEST(LcdRendererOutOfGameTest, ShowsAnEmptyNameWhenNoAuthSuccessWasEverReceived)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(TopBar::ForPlayer("").WithLinkCut(), ScreenPresenter{}.ScreenForOutOfGame())).Times(1);

    lcdRenderer.ShowOutOfGame();
}

TEST(LcdRendererLinkLostTest, ShowsTheConnectionLostScreenWithTheCutLinkAndTheLastKnownName)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01").WithLinkCut(), ScreenPresenter{}.ScreenForConnectionLost(1))).Times(1);

    lcdRenderer.ShowLinkLost(1);
}

TEST(LcdRendererLinkLostTest, NumbersTheAttemptItIsGiven)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(::testing::_, ScreenPresenter{}.ScreenForConnectionLost(3))).Times(1);

    lcdRenderer.ShowLinkLost(3);
}

TEST(LcdRendererLinkLostTest, KeepsTheNameOfTheLastAuthSuccessAfterOtherMessages)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_02"));
    lcdRenderer.Apply(HubMessage{"buzz_accepted"});

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_02").WithLinkCut(), ::testing::_)).Times(1);

    lcdRenderer.ShowLinkLost(1);
}

TEST(LcdRendererLinkLostTest, ShowsAnEmptyNameWhenNoAuthSuccessWasEverReceived)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    EXPECT_CALL(mockScreen, Display(TopBar::ForPlayer("").WithLinkCut(), ::testing::_)).Times(1);

    lcdRenderer.ShowLinkLost(1);
}

TEST(LcdRendererLinkLostTest, AnAuthSuccessAfterTheLossShowsALinkedTopBarAgain)
{
    MockScreen mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));
    lcdRenderer.ShowLinkLost(1);

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock}})).Times(1);

    lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"));
}

// `question_media` de type son (US-FW-020 CA-2, CA-4, CA-7) : l'écran « Écoute bien ! » remplace l'écran d'un buzzer Inerte, sous le bandeau du haut de l'`auth_success` ; un buzzer armé ignore le message en entier.
class LcdRendererQuestionSoundTest : public ::testing::Test
{
protected:
    testing::StrictMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    static HubMessage QuestionSound()
    {
        return HubMessage{"question_media"}.WithQuestionIndex(2).WithMedia("sound").WithUrl("http://hub/media/q3.wav");
    }

    void SignIn()
    {
        EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_05"), testing::_));
        lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_05"));
    }
};

TEST_F(LcdRendererQuestionSoundTest, ShowsTheListenScreenUnderTheTopBarOfTheAccount)
{
    SignIn();

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_05"), ScreenModel{WaitingScreen{"Écoute bien !", "Question 3", WaitingSymbol::Kind::Speaker}})).Times(1);

    lcdRenderer.Apply(QuestionSound());
}

TEST_F(LcdRendererQuestionSoundTest, IsIgnoredByAnArmedBuzzer)
{
    SignIn();
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(true));

    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(0);

    lcdRenderer.Apply(QuestionSound());
}

// `question_media` de type photo (US-FW-020 CA-3, CA-4, CA-8) : l'attente « Question N » remplace l'écran d'un buzzer Inerte, aussitôt, et le chargement de la photo est demandé ensuite ;
// tout autre écran qui la remplace l'annule, pour que la photo ne soit jamais dessinée sur un écran qui n'est plus celui de son attente.
class LcdRendererQuestionImageTest : public ::testing::Test
{
protected:
    testing::NiceMock<MockScreen> mockScreen;
    testing::NiceMock<MockArmedModeReader> armedModeReader;
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    testing::StrictMock<MockPhotoRequests> photoRequests;
    LcdRenderer lcdRenderer{mockScreen, armedModeReader, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};

    static HubMessage QuestionImage()
    {
        return HubMessage{"question_media"}.WithQuestionIndex(2).WithMedia("image").WithUrl("http://hub/uploads/q3.jpg");
    }

    void SetUp() override
    {
        lcdRenderer.UsePhotoRequests(photoRequests);
        EXPECT_CALL(photoRequests, Cancel()).Times(testing::AnyNumber()); // l'`auth_success` de départ
        lcdRenderer.Apply(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_05"));
        testing::Mock::VerifyAndClearExpectations(&photoRequests);
    }
};

TEST_F(LcdRendererQuestionImageTest, ShowsTheWaitUnderTheTopBarThenRequestsThePhoto)
{
    testing::InSequence inOrder;
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_05"), ScreenModel{TextScreen{"Question 3"}}));
    EXPECT_CALL(photoRequests, Request("http://hub/uploads/q3.jpg"));

    lcdRenderer.Apply(QuestionImage());
}

TEST_F(LcdRendererQuestionImageTest, IsIgnoredByAnArmedBuzzer)
{
    ON_CALL(armedModeReader, IsArmed()).WillByDefault(testing::Return(true));
    EXPECT_CALL(mockScreen, Display(testing::_, testing::_)).Times(0);
    EXPECT_CALL(photoRequests, Request(testing::_)).Times(0);
    EXPECT_CALL(photoRequests, Cancel()).Times(0);

    lcdRenderer.Apply(QuestionImage());
}

TEST_F(LcdRendererQuestionImageTest, IsCancelledByTheNextScreen)
{
    EXPECT_CALL(photoRequests, Request(testing::_));
    lcdRenderer.Apply(QuestionImage());

    EXPECT_CALL(photoRequests, Cancel());
    lcdRenderer.Apply(HubMessage{"question_title"}.WithQuestionIndex(2).WithTitle("Capitale de la France ?"));
}

TEST_F(LcdRendererQuestionImageTest, IsCancelledByTheSoundOfTheSameQuestion)
{
    EXPECT_CALL(photoRequests, Request(testing::_));
    lcdRenderer.Apply(QuestionImage());

    EXPECT_CALL(photoRequests, Cancel());
    lcdRenderer.Apply(HubMessage{"question_media"}.WithQuestionIndex(2).WithMedia("sound").WithUrl("http://hub/uploads/q3.wav"));
}

TEST_F(LcdRendererQuestionImageTest, IsNotCancelledByAMessageThatLeavesTheScreenUnchanged)
{
    EXPECT_CALL(photoRequests, Request(testing::_));
    lcdRenderer.Apply(QuestionImage());

    EXPECT_CALL(photoRequests, Cancel()).Times(0);
    lcdRenderer.Apply(HubMessage{"timer_tick"}.WithRemainingSeconds(5));
}

TEST_F(LcdRendererQuestionImageTest, IsCancelledByTheLossOfTheLink)
{
    EXPECT_CALL(photoRequests, Request(testing::_));
    lcdRenderer.Apply(QuestionImage());

    EXPECT_CALL(photoRequests, Cancel());
    lcdRenderer.ShowLinkLost(1);
}

TEST_F(LcdRendererQuestionImageTest, IsCancelledByTheElimination)
{
    EXPECT_CALL(photoRequests, Request(testing::_));
    lcdRenderer.Apply(QuestionImage());

    EXPECT_CALL(photoRequests, Cancel());
    lcdRenderer.ShowOutOfGame();
}

