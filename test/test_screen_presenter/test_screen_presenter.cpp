#include <gtest/gtest.h>
#include <tuple>
#include "BoardPanel.h"
#include "ScreenPresenter.h"
#include "../mocks/ExpectedTexts.h"

// Les essais ne nomment que les champs de `ScreenContext` qui comptent pour eux : les autres prennent ici la valeur « rien retenu » ; la production, elle, les renseigne tous (`LcdRenderer`).
static ScreenModel ScreenOf(const ScreenPresenter &presenter, const HubMessage &message, bool questionArmed, bool buzzerBuzzed = false,
                            const std::optional<SpeedOpeningScreen> &retainedOpening = std::nullopt, const std::string &retainedQuestionHeader = "", const std::string &buzzerUsername = "")
{
    return presenter.ScreenFor(message, ScreenContext{questionArmed, buzzerBuzzed, retainedOpening, retainedQuestionHeader, buzzerUsername});
}

TEST(ScreenPresenterTest, AuthSuccessPresentsTheWaitForTheGameMasterWithAClock)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"auth_success"}, false);

    EXPECT_EQ((ScreenModel{WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock}}), screen);
}

// US-FW-019 CA-9 : une partie abandonnée ramène l'attente D4, buzzer Inerte ou armé ; le `game_id` du message n'est pas lu.
TEST(ScreenPresenterTest, GameAbandonedPresentsTheWaitForTheGameMasterWithAClockWhetherOrNotAQuestionIsArmed)
{
    ScreenPresenter presenter;

    EXPECT_EQ((ScreenModel{WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock}}), ScreenOf(presenter, HubMessage{"game_abandoned"}, false));
    EXPECT_EQ((ScreenModel{WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock}}), ScreenOf(presenter, HubMessage{"game_abandoned"}, true));
}

TEST(ScreenPresenterTopBarTest, GameAbandonedKeepsTheVisibleTopBarWithTheNameOfThePlayer)
{
    ScreenPresenter presenter;
    const TopBar visible = TopBar::ForAccount("quiz_buzzer_01").WithPlayerName("Camille");

    EXPECT_EQ(visible, presenter.TopBarFor(HubMessage{"game_abandoned"}, visible));
}

TEST(ScreenPresenterTest, GameResumedPresentsTheWaitForAQuestionWithAPlayTriangle)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"game_resumed"}, false);

    EXPECT_EQ((ScreenModel{WaitingScreen{"Partie en cours", "En attente d’une question", WaitingSymbol::Kind::Play}}), screen);
}

TEST(ScreenPresenterTest, GameResumedPresentsTheWaitForAQuestionEvenWhenAQuestionIsArmed)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"game_resumed"}, true);

    EXPECT_EQ((ScreenModel{WaitingScreen{"Partie en cours", "En attente d’une question", WaitingSymbol::Kind::Play}}), screen);
}

class MessageWithoutDisplayTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(MessageWithoutDisplayTest, LeavesTheScreenUnchanged)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{GetParam()}, false);

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

INSTANTIATE_TEST_SUITE_P(
    MessagesLeavingTheScreenUnchanged,
    MessageWithoutDisplayTest,
    ::testing::Values("play_sound_url", "play_system_sound", "token_expiring_soon", "unknown_type"));

// « Trop tard » (US-FW-011 CA-9, US-FW-012 CA-12, décision #128 Q3) : sous l'en-tête de la question retenue ; `timer_end` ne porte aucun champ, le numéro vient de l'appelant.
TEST(ScreenPresenterTimerEndTest, PresentsTooLateUnderTheRetainedQuestionHeaderWhenAQuestionIsArmed)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"timer_end"}, true, false, std::nullopt, "Question 3");

    EXPECT_EQ(ScreenModel{TimeUpScreen{"Question 3"}}, screen);
}

TEST(ScreenPresenterTimerEndTest, PresentsTheHeaderQuestionAloneWhenNoHeaderIsRetained)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"timer_end"}, true);

    EXPECT_EQ(ScreenModel{TimeUpScreen{"Question"}}, screen);
}

TEST(ScreenPresenterTimerEndTest, LeavesTheScreenUnchangedWhenNoQuestionIsArmed)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"timer_end"}, false, false, std::nullopt, "Question 3");

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

// `buzz_unlocked` n'est rendu que par un buzzer Inerte (US-FW-002 CA-2, US-FW-012 CA-13), et même un buzzer armé qui aurait un titre retenu ne le rend pas.
TEST(ArmingOpeningMessageTest, LeavesTheScreenUnchangedWhenAQuestionIsAlreadyArmed)
{
    ScreenPresenter presenter;
    const std::optional<SpeedOpeningScreen> retained = SpeedOpeningScreen{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge"};

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, ScreenOf(presenter, HubMessage{"buzz_unlocked"}, true));
    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, ScreenOf(presenter, HubMessage{"buzz_unlocked"}, true, false, retained));
}

// Le message ne porte ni le titre ni le numéro : l'écran d'ouverture revient tel qu'il a été retenu (US-FW-012 CA-11), son chrono reparti de `remaining_seconds` (CA-3, décision #246)
// sur le temps total de la question retenue (l'anneau garde sa part).
TEST(ArmingOpeningMessageTest, PresentsTheRetainedOpeningScreenWithTheCountdownRestartedFromTheRemainingSeconds)
{
    ScreenPresenter presenter;
    const SpeedOpeningScreen retained{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge", Countdown{30, 30}};

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_unlocked"}.WithRemainingSeconds(12), false, false, retained);

    const ScreenModel expected = SpeedOpeningScreen{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge", Countdown{12, 30}};
    EXPECT_EQ(expected, screen);
}

// L'ouverture retenue sans chrono (ni `time_limit` ni `remaining_seconds` à son `question_open`) : le chrono de `buzz_unlocked` a pour total ce qui reste.
TEST(ArmingOpeningMessageTest, RestartsTheCountdownOfAnOpeningWithoutOneOnTheRemainingSeconds)
{
    ScreenPresenter presenter;
    const SpeedOpeningScreen retained{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge"};

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_unlocked"}.WithRemainingSeconds(12), false, false, retained);

    const ScreenModel expected = SpeedOpeningScreen{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge", Countdown{12, 12}};
    EXPECT_EQ(expected, screen);
}

// Sans `remaining_seconds`, le chrono retenu serait faux (il a continué à décompter dans l'écran d'avant) : l'écran revient sans chrono (décision #246).
TEST(ArmingOpeningMessageTest, PresentsTheRetainedOpeningScreenWithoutACountdownWhenTheMessageHasNoRemainingSeconds)
{
    ScreenPresenter presenter;
    const SpeedOpeningScreen retained{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge", Countdown{30, 30}};

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_unlocked"}, false, false, retained);

    const ScreenModel expected = SpeedOpeningScreen{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge"};
    EXPECT_EQ(expected, screen);
}

// Sans titre retenu (connexion tardive) : l'écran d'ouverture à zone de titre vide (US-FW-012 CA-11).
TEST(ArmingOpeningMessageTest, PresentsAnOpeningScreenWithAnEmptyTitleWhenNothingIsRetained)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_unlocked"}, false);

    const ScreenModel expected = SpeedOpeningScreen{"Question", "", "Appuie sur le bouton rouge"};
    EXPECT_EQ(expected, screen);
}

// `question_open` est le début d'une question, jamais un doublon : il est rendu buzzer armé ou non (US-FW-012 CA-13, décision #101).
// L'écran d'ouverture (US-FW-012 CA-1) : « Question N », N = `question_index` + 1, le titre tel quel et le pied.
class QuestionOpenTest : public ::testing::TestWithParam<bool>
{
};

TEST_P(QuestionOpenTest, PresentsTheOpeningScreenWhetherOrNotAQuestionIsArmed)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_open"}.WithQuestionIndex(2).WithTitle("Quelle est la capitale du Portugal ?"), GetParam());

    const ScreenModel expected = SpeedOpeningScreen{"Question 3", "Quelle est la capitale du Portugal ?", "Appuie sur le bouton rouge"};
    EXPECT_EQ(expected, screen);
}

INSTANTIATE_TEST_SUITE_P(
    ArmedOrNot,
    QuestionOpenTest,
    ::testing::Values(false, true));

// Le chrono de l'en-tête (US-FW-012 CA-3, décision #246) : même règle que celui des propositions (US-FW-011 CA-7), `remaining_seconds` d'abord (rejeu à la reconnexion), sinon `time_limit`, qui est aussi le total de l'anneau.
static const std::string OpeningTitle = "Quelle est la capitale du Portugal ?";

static std::optional<Countdown> CountdownOfTheOpening(const HubMessage &questionOpen)
{
    ScreenPresenter presenter;
    return std::get<SpeedOpeningScreen>(ScreenOf(presenter, questionOpen.WithTitle(OpeningTitle), false)).countdown;
}

TEST(QuestionOpenCountdownTest, StartsFromTheTimeLimit)
{
    EXPECT_EQ(CountdownOfTheOpening(HubMessage{"question_open"}.WithTimeLimit(30)), (Countdown{30, 30}));
}

TEST(QuestionOpenCountdownTest, StartsFromTheRemainingSecondsOfAReplayOnTheTimeLimitAsTotal)
{
    EXPECT_EQ(CountdownOfTheOpening(HubMessage{"question_open"}.WithTimeLimit(30).WithRemainingSeconds(10)), (Countdown{10, 30}));
}

TEST(QuestionOpenCountdownTest, StartsFromTheRemainingSecondsAloneWhenThereIsNoTimeLimit)
{
    EXPECT_EQ(CountdownOfTheOpening(HubMessage{"question_open"}.WithRemainingSeconds(10)), (Countdown{10, 10}));
}

TEST(QuestionOpenCountdownTest, HasNoCountdownWithoutTimeLimitNorRemainingSeconds)
{
    EXPECT_EQ(CountdownOfTheOpening(HubMessage{"question_open"}), std::nullopt);
}

// Un `timer_tick` ne remplace jamais l'écran, armé ou non, avec ou sans `remaining_seconds` (US-FW-011 CA-8, US-FW-012 CA-4).
class TimerTickTest : public ::testing::TestWithParam<std::tuple<bool, HubMessage>>
{
};

TEST_P(TimerTickTest, LeavesTheScreenUnchanged)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, std::get<1>(GetParam()), std::get<0>(GetParam()));

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

INSTANTIATE_TEST_SUITE_P(
    ArmedOrNotWithOrWithoutRemainingSeconds,
    TimerTickTest,
    ::testing::Combine(
        ::testing::Bool(),
        ::testing::Values(HubMessage{"timer_tick"}.WithRemainingSeconds(25), HubMessage{"timer_tick"}.WithRemainingSeconds(0), HubMessage{"timer_tick"})));

// US-FW-011 CA-1, US-FW-008 CA-6 : la pastille « Question N » et le titre sont deux éléments du même écran.
TEST(ScreenPresenterQuestionTitleTest, PresentsTheQuestionNumberAndTheTitleSeparately)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_title"}.WithQuestionIndex(2).WithTitle("Quel fleuve traverse Lisbonne ?"), false);

    const ScreenModel expected = QuestionTitleScreen{"Question 3", "Quel fleuve traverse Lisbonne ?"};
    EXPECT_EQ(expected, screen);
}

TEST(ScreenPresenterQuestionTitleTest, LeavesTheScreenUnchangedWithoutQuestionIndexOrTitle)
{
    ScreenPresenter presenter;

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, ScreenOf(presenter, HubMessage{"question_title"}.WithTitle("Quel fleuve ?"), false));
    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, ScreenOf(presenter, HubMessage{"question_title"}.WithQuestionIndex(2), false));
}

TEST(ScreenPresenterQuestionChoicesTest, PresentsTheFourChoicesAsZones)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_choices"}.WithChoices({"Paris", "Lyon", "Nice", "Lille"}), false);

    const ScreenModel expected = ZonesScreen{{"Paris", "Lyon", "Nice", "Lille"}, "Question"};
    EXPECT_EQ(expected, screen);
}

TEST(ScreenPresenterQuestionChoicesTest, PresentsTheQuestionNumberFromTheMessageAsTheHeaderOfTheZones)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_choices"}.WithQuestionIndex(2).WithChoices({"Paris", "Lyon", "Nice", "Lille"}), false);

    const ScreenModel expected = ZonesScreen{{"Paris", "Lyon", "Nice", "Lille"}, "Question 3"};
    EXPECT_EQ(expected, screen);
}

// Le chrono de l'en-tête (US-FW-011 CA-3, CA-7) : d'où il part et le temps total que son anneau représente.
static std::optional<Countdown> CountdownOf(const HubMessage &questionChoices)
{
    const ScreenModel screen = ScreenOf(ScreenPresenter{}, questionChoices.WithChoices({"Paris", "Lyon", "Nice", "Lille"}), false);
    return std::get<ZonesScreen>(screen).countdown;
}

TEST(ScreenPresenterCountdownTest, TheCountdownOfAQuestionStartsAtItsTimeLimit)
{
    EXPECT_EQ(CountdownOf(HubMessage{"question_choices"}.WithTimeLimit(30)), (Countdown{30, 30}));
}

// Le rejeu du hub à la reconnexion porte les deux : le chrono part de ce qui reste, l'anneau montre la part du temps total (choix d'Olivier du 2026-12-21, US-FW-015 CA-7).
TEST(ScreenPresenterCountdownTest, TheCountdownOfAReplayedQuestionStartsAtTheRemainingSecondsOfTheTimeLimit)
{
    EXPECT_EQ(CountdownOf(HubMessage{"question_choices"}.WithTimeLimit(30).WithRemainingSeconds(10)), (Countdown{10, 30}));
}

TEST(ScreenPresenterCountdownTest, TheRemainingSecondsAloneAreTheTotalTimeToo)
{
    EXPECT_EQ(CountdownOf(HubMessage{"question_choices"}.WithRemainingSeconds(10)), (Countdown{10, 10}));
}

TEST(ScreenPresenterCountdownTest, AQuestionWithNeitherDurationHasNoCountdown)
{
    EXPECT_EQ(CountdownOf(HubMessage{"question_choices"}), std::nullopt);
}

TEST(ScreenPresenterQuestionChoicesTest, LeavesTheScreenUnchangedWhenAQuestionIsAlreadyArmed)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_choices"}.WithChoices({"Paris", "Lyon", "Nice", "Lille"}), true);

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

TEST(ScreenPresenterQuestionChoicesTest, LeavesTheScreenUnchangedWithoutChoices)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_choices"}, false);

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

// US-FW-013 CA-2, CA-3, CA-5 : le résultat MCQ garde la mise en page de la question (en-tête d'une ligne, zones à leur place, bonne réponse en évidence) ; le texte en deux lignes est celui du repli sans propositions (CA-6).
// Les zones sont laissées vides : `RetainingScreen` les remplit. Un joueur qui a la bonne réponse a sa zone marquée, qui est celle de la bonne réponse (CA-4 réécrit).
TEST(ScreenPresenterQuestionResultTest, McqResultOfAPlayerWhoWasRightPresentsTheOneLineHeaderAndTheCorrectZoneHighlighted)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_result"}.WithCorrectAnswer("B").WithPlayerAnswer("B"), false);

    const ScreenModel expected = MarkedZonesScreen{ExpectedTexts::McqResultHeader("B", "B"), {}, 1, 1, ExpectedTexts::McqResultWithoutZones("B", "B")};
    EXPECT_EQ(expected, screen);
}

// US-FW-013 CA-4 : la réponse fausse du joueur (une lettre de A à D, différente de la bonne) marque sa zone ; le message seul le dit, sans lire `correct`.
TEST(ScreenPresenterQuestionResultTest, McqResultOfAPlayerWhoWasWrongMarksTheZoneOfHisAnswer)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_result"}.WithCorrectAnswer("B").WithPlayerAnswer("C"), false);

    const ScreenModel expected = MarkedZonesScreen{ExpectedTexts::McqResultHeader("B", "C"), {}, 1, 2, ExpectedTexts::McqResultWithoutZones("B", "C")};
    EXPECT_EQ(expected, screen);
}

TEST(ScreenPresenterQuestionResultTest, McqResultWithCorrectAnswerAHighlightsTheFirstZone)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_result"}.WithCorrectAnswer("A"), false);

    const ScreenModel expected = MarkedZonesScreen{ExpectedTexts::McqResultHeader("A"), {}, 0, std::nullopt, ExpectedTexts::McqResultWithoutZones("A")};
    EXPECT_EQ(expected, screen);
}

// US-FW-013 CA-7 à CA-9, CA-11 : un résultat SPEED est un bandeau d'état (verdict, gain), le libellé « Bonne réponse » et la réponse attendue, sans zone ni chrono.
TEST(ScreenPresenterQuestionResultTest, SpeedResultThatIsCorrectPresentsTheValidatedBannerWithItsPointsAndTheExpectedAnswer)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(true).WithPointsEarned(10), false);

    const ScreenModel expected = SpeedResultScreen{"Validé · +10 pts", "Bonne réponse", "Paris", SpeedVerdict::Validated};
    EXPECT_EQ(expected, screen);
}

TEST(ScreenPresenterQuestionResultTest, SpeedResultThatIsCorrectWithoutPointsPresentsTheValidatedBannerAlone)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(true), false);

    const ScreenModel expected = SpeedResultScreen{"Validé", "Bonne réponse", "Paris", SpeedVerdict::Validated};
    EXPECT_EQ(expected, screen);
}

TEST(ScreenPresenterQuestionResultTest, SpeedResultThatIsNotCorrectPresentsRateWhenTheBuzzerBuzzed)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(false), false, true);

    const ScreenModel expected = SpeedResultScreen{"Raté", "Bonne réponse", "Paris", SpeedVerdict::Missed};
    EXPECT_EQ(expected, screen);
}

TEST(ScreenPresenterQuestionResultTest, SpeedResultThatIsNotCorrectPresentsQuestionTermineeWhenTheBuzzerDidNotBuzz)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(false), false, false);

    const ScreenModel expected = SpeedResultScreen{"Question terminée", "Bonne réponse", "Paris", SpeedVerdict::Over};
    EXPECT_EQ(expected, screen);
}

TEST(ScreenPresenterQuestionResultTest, SpeedResultCarriesAnAnswerOfFortyCharactersAsItIs)
{
    ScreenPresenter presenter;
    const std::string answer(40, 'W');

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_result"}.WithCorrectAnswer(answer).WithCorrect(true), false);

    const ScreenModel expected = SpeedResultScreen{"Validé", "Bonne réponse", answer, SpeedVerdict::Validated};
    EXPECT_EQ(expected, screen);
}

// Nés verts (contrat de CA-1 et CA-10) : un `correct_answer` autre qu'une lettre de A à D seule est un résultat SPEED ; sans `correct`, l'écran ne change pas.
class SpeedAnswerThatLooksLikeAChoiceTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(SpeedAnswerThatLooksLikeAChoiceTest, IsStillPresentedAsASpeedResult)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_result"}.WithCorrectAnswer(GetParam()).WithCorrect(true), false);

    const ScreenModel expected = SpeedResultScreen{"Validé", "Bonne réponse", GetParam(), SpeedVerdict::Validated};
    EXPECT_EQ(expected, screen);
}

INSTANTIATE_TEST_SUITE_P(
    LowerCaseLetterTwoLettersAndAWord,
    SpeedAnswerThatLooksLikeAChoiceTest,
    ::testing::Values("b", "AB", "Berlin"));

TEST(ScreenPresenterQuestionResultTest, SpeedResultWithoutTheCorrectFlagLeavesTheScreenUnchanged)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_result"}.WithCorrectAnswer("Paris"), false, true);

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

TEST(ScreenPresenterAnswerReceivedTest, PresentsItsTextAsTheHeaderOfTheKeptZones)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"answer_received"}, false);

    EXPECT_EQ(ScreenModel{MarkedZonesScreen{"Réponse enregistrée"}}, screen);
}

using ChosenLetterCase = std::pair<char, size_t>;

class TappedAnswerTest : public ::testing::TestWithParam<ChosenLetterCase>
{
};

TEST_P(TappedAnswerTest, PresentsTheChosenZoneWithoutText)
{
    ScreenPresenter presenter;

    const ScreenModel screen = presenter.ScreenForTappedAnswer(GetParam().first);

    const ScreenModel expected = MarkedZonesScreen{"", {}, GetParam().second, std::nullopt, "", true}; // le choix du joueur, pas la bonne réponse (US-FW-011 CA-10)
    EXPECT_EQ(expected, screen);
}

INSTANTIATE_TEST_SUITE_P(
    TheFourChoiceLetters,
    TappedAnswerTest,
    ::testing::Values(ChosenLetterCase{'A', 0}, ChosenLetterCase{'B', 1}, ChosenLetterCase{'C', 2}, ChosenLetterCase{'D', 3}));

TEST(ScreenPresenterLocalFeedbackTest, AnUnknownTappedLetterLeavesTheScreenUnchanged)
{
    ScreenPresenter presenter;

    const ScreenModel screen = presenter.ScreenForTappedAnswer('Z');

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

TEST(ScreenPresenterLocalFeedbackTest, ABuzzSentPresentsTheHeaderAndTheWaitingLabel)
{
    ScreenPresenter presenter;

    const ScreenModel screen = presenter.ScreenForBuzzSent();

    const ScreenModel expected = BuzzSentScreen{"Buzz envoyé", "En attente de confirmation"};
    EXPECT_EQ(expected, screen);
}

TEST(ScreenPresenterStartupTest, ARefusedLoginPresentsTheReasonAndWhoToWarn)
{
    ScreenPresenter presenter;

    const ScreenModel screen = presenter.ScreenForLoginRefused();

    const ScreenModel expected = LoginRefusedScreen{"Connexion refusée", "Le hub n’a pas accepté ce buzzer", "Préviens le maître du jeu"};
    EXPECT_EQ(expected, screen);
}

TEST(ScreenPresenterStartupTest, TheInitScreenPresentsTheLogoAndTheConnectionLabelOnThreeLines)
{
    ScreenPresenter presenter;

    const ScreenModel screen = presenter.ScreenForInit();

    EXPECT_EQ(ScreenModel{TextScreen{"Buzz’\nO’Live\nConnexion…"}}, screen);
}

// US-FW-024 CA-8 : l'écran d'appairage, ses textes exacts et le nom que le buzzer annonce en Bluetooth.
TEST(ScreenPresenterStartupTest, ThePairingScreenCarriesTheBuzzerNameAndWhereToPairIt)
{
    ScreenPresenter presenter;

    const ScreenModel screen = presenter.ScreenForPairing("BuzzOLive-7A3F");

    EXPECT_EQ((ScreenModel{PairingScreen{"Appairage", "BuzzOLive-7A3F", "Dans Buzz’O’Live sur le PC : Buzzers > Ajouter"}}), screen);
}

// US-FW-009 CA-1 : le bandeau entier ; un compte hors des dix du hub n'a pas de couleur (CA-9), le nom est celui de l'`username`, retenu aussi comme compte (US-FW-017 CA-4).
TEST(ScreenPresenterTopBarTest, AuthSuccessShowsTheUsernameInTheTopBar)
{
    ScreenPresenter presenter;

    const TopBar topBar = presenter.TopBarFor(HubMessage{"auth_success"}.WithUsername("Camille"), TopBar::ForPlayer("ancien nom").WithLinkCut());

    EXPECT_EQ((TopBar{"Camille", false, std::nullopt, "Camille"}), topBar);
}

// US-FW-009 CA-9 : le buzzer déduit seul sa couleur de son compte, l'`username` de l'`auth_success` ; aucun message du hub ne la porte.
TEST(ScreenPresenterTopBarTest, AuthSuccessGivesTheTopBarThePlayerColorOfTheAccount)
{
    ScreenPresenter presenter;

    const TopBar topBar = presenter.TopBarFor(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_02"), TopBar::ForPlayer("ancien nom").WithLinkCut());

    EXPECT_EQ((TopBar{"quiz_buzzer_02", false, 0x5B8DEFu, "quiz_buzzer_02"}), topBar);
}

TEST(ScreenPresenterTopBarTest, TheInitTopBarIsVisibleWithAnEmptyNameAndACutLink)
{
    ScreenPresenter presenter;

    const TopBar topBar = presenter.TopBarForInit();

    EXPECT_EQ(TopBar::ForPlayer("").WithLinkCut(), topBar);
}

class MessageKeepingTheTopBarTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(MessageKeepingTheTopBarTest, KeepsTheVisibleTopBarWithItsNameItsLinkAndItsPlayerColor)
{
    ScreenPresenter presenter;

    const TopBar visible = TopBar::ForAccount("quiz_buzzer_01").WithPlayerName("Camille").WithLinkCut();

    // Un message qui porte un autre nom (`buzz_locked` : celui qui a buzzé) ne le met pas dans le bandeau (US-FW-009 CA-2).
    const TopBar topBar = presenter.TopBarFor(HubMessage{GetParam()}.WithParticipantName("Julien"), visible);

    EXPECT_EQ(visible, topBar);
}

INSTANTIATE_TEST_SUITE_P(
    MessagesKeepingTheTopBar,
    MessageKeepingTheTopBarTest,
    ::testing::Values("question_open", "question_title", "question_choices", "question_result", "question_media",
                      "timer_tick", "timer_end", "buzz_locked", "buzz_accepted", "buzz_unlocked", "buzz_invalidated", "answer_received",
                      "intermediate_ranking", "game_completed", "unknown_type"));

TEST(ScreenPresenterTopBarTest, AuthSuccessWithoutUsernameShowsAnEmptyName)
{
    ScreenPresenter presenter;

    const TopBar topBar = presenter.TopBarFor(HubMessage{"auth_success"}, TopBar::ForPlayer("ancien nom").WithLinkCut());

    EXPECT_EQ(TopBar::ForPlayer(""), topBar);
}

TEST(ScreenPresenterTopBarTest, AuthSuccessShowsALinkedTopBar)
{
    ScreenPresenter presenter;

    const TopBar topBar = presenter.TopBarFor(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_01"), TopBar::ForPlayer("ancien nom").WithLinkCut());

    EXPECT_FALSE(topBar.linkCut);
}

// US-FW-009 CA-2 : le démarrage et la reprise d'une partie portent le nom donné au joueur ; la liaison et la couleur du compte (CA-9) ne changent pas.
class MessageGivingThePlayerNameTest : public ::testing::TestWithParam<std::string>
{
};

INSTANTIATE_TEST_SUITE_P(GameStartedAndResumed, MessageGivingThePlayerNameTest, ::testing::Values("game_started", "game_resumed"));

TEST_P(MessageGivingThePlayerNameTest, PutsTheNameOfThePlayerInPlaceOfTheAccountAndChangesNothingElse)
{
    ScreenPresenter presenter;

    const TopBar topBar = presenter.TopBarFor(HubMessage{GetParam()}.WithParticipantName("Camille"), TopBar::ForAccount("quiz_buzzer_02").WithLinkCut());

    EXPECT_EQ((TopBar{"Camille", true, 0x5B8DEFu, "quiz_buzzer_02"}), topBar);
}

// US-FW-009 CA-2 : un buzzer sans joueur (`null`, donc un nom non lu) revient à son compte et ne garde pas le nom d'une partie précédente.
TEST_P(MessageGivingThePlayerNameTest, WithoutANamePutsTheAccountBackInPlaceOfTheNameOfAnEarlierGame)
{
    ScreenPresenter presenter;

    const TopBar topBar = presenter.TopBarFor(HubMessage{GetParam()}, TopBar::ForAccount("quiz_buzzer_02").WithPlayerName("Camille").WithLinkCut());

    EXPECT_EQ((TopBar{"quiz_buzzer_02", true, 0x5B8DEFu, "quiz_buzzer_02"}), topBar);
}

// US-FW-009 CA-2 : à la reconnexion du même compte, le nom du joueur reste, sans retour au compte avant `game_resumed` ; la liaison redevient « liée » (CA-4).
TEST(ScreenPresenterTopBarTest, AuthSuccessOfTheSameAccountKeepsTheNameOfThePlayerAndLinksTheTopBarAgain)
{
    ScreenPresenter presenter;

    const TopBar topBar = presenter.TopBarFor(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_02"), TopBar::ForAccount("quiz_buzzer_02").WithPlayerName("Camille").WithLinkCut());

    EXPECT_EQ((TopBar{"Camille", false, 0x5B8DEFu, "quiz_buzzer_02"}), topBar);
}

// Né vert (contrat, US-FW-009 CA-2) : un autre compte, ou un `auth_success` sans `username`, repart du compte reçu ; le nom d'un autre joueur ne reste pas.
TEST(ScreenPresenterTopBarTest, AuthSuccessOfAnotherAccountOrWithoutUsernameForgetsTheNameOfThePlayer)
{
    ScreenPresenter presenter;
    const TopBar visible = TopBar::ForAccount("quiz_buzzer_02").WithPlayerName("Camille").WithLinkCut();

    EXPECT_EQ(TopBar::ForAccount("quiz_buzzer_03"), presenter.TopBarFor(HubMessage{"auth_success"}.WithUsername("quiz_buzzer_03"), visible));
    EXPECT_EQ(TopBar::ForPlayer(""), presenter.TopBarFor(HubMessage{"auth_success"}, visible));
}

// La géométrie de la dalle de 800 x 480 px (US-FW-012 CA-5) : sous le bandeau du haut, l'en-tête, la zone du titre et le pied se partagent toute la hauteur,
// sans reste ni recouvrement ; la zone du titre est la même sur les écrans de rapidité qui en portent une.
TEST(SpeedOpeningScreenGeometryTest, TheHeaderTheTitleZoneAndTheFooterFillThePanelUnderTheTopBar)
{
    const int panelHeight = BoardPanel.height;

    EXPECT_EQ(panelHeight, TopBar::Height + SpeedOpeningScreen::HeaderHeight + SpeedOpeningScreen::TitleZoneHeight + SpeedOpeningScreen::FooterHeight);
}

// Le bandeau d'état de la rapidité (US-FW-012 CA-8 et CA-9, décision #115) : un seul modèle d'écran pour « À toi ! » et « X a buzzé », avec le titre retenu de l'écran
// d'ouverture. Le nom est porté entier : sa troncature se mesure à l'adaptateur (`StatusBannerText`).
namespace
{
const SpeedOpeningScreen RetainedOpening{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge"};
}

TEST(StatusBannerPresenterTest, YourTurnPresentsTheBannerWithTheRetainedTitleAndTheAnswerAloudFooter)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_accepted"}, false, false, RetainedOpening);

    const ScreenModel expected = StatusBannerScreen{"", "À toi !", "Quel est le plus long fleuve de France ?", "Réponds à voix haute"};
    EXPECT_EQ(expected, screen);
}

TEST(StatusBannerPresenterTest, YourTurnWithoutARetainedTitlePresentsTheBannerAndTheFooterAlone)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_accepted"}, false);

    const ScreenModel expected = StatusBannerScreen{"", "À toi !", "", "Réponds à voix haute"};
    EXPECT_EQ(expected, screen);
}

TEST(StatusBannerPresenterTest, WhoBuzzedPresentsTheParticipantNameWithTheRetainedTitleAndNoFooter)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_locked"}.WithBuzzerUsername("quiz_buzzer_02").WithParticipantName("Julien"), false, false, RetainedOpening);

    const ScreenModel expected = StatusBannerScreen{"Julien", " a buzzé", "Quel est le plus long fleuve de France ?", ""};
    EXPECT_EQ(expected, screen);
}

// Le temps qu'il restait quand l'autre a buzzé (US-FW-012 CA-9, décision #246 : rouvre « rien sur X a buzzé ») : `remaining_seconds` du hub, tenu, sur le total de la question retenue.
TEST(StatusBannerPresenterTest, WhoBuzzedCarriesTheHeldCountdownOfTheRemainingSecondsOnTheTotalOfTheRetainedQuestion)
{
    ScreenPresenter presenter;
    const SpeedOpeningScreen opening{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge", Countdown{30, 30}};

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_locked"}.WithParticipantName("Julien").WithRemainingSeconds(14), false, false, opening);

    const ScreenModel expected = StatusBannerScreen{"Julien", " a buzzé", "Quel est le plus long fleuve de France ?", "", Countdown{14, 30}};
    EXPECT_EQ(expected, screen);
}

// Sans question retenue (connexion tardive) ou sans chrono retenu, le total est le temps restant : l'anneau est plein.
TEST(StatusBannerPresenterTest, WhoBuzzedHasAFullRingWhenNoCountdownIsRetained)
{
    ScreenPresenter presenter;

    const ScreenModel withoutOpening = ScreenOf(presenter, HubMessage{"buzz_locked"}.WithParticipantName("Julien").WithRemainingSeconds(14), false);
    const ScreenModel withoutCountdown = ScreenOf(presenter, HubMessage{"buzz_locked"}.WithParticipantName("Julien").WithRemainingSeconds(14), false, false, RetainedOpening);

    EXPECT_EQ(std::get<StatusBannerScreen>(withoutOpening).countdown, (Countdown{14, 14}));
    EXPECT_EQ(std::get<StatusBannerScreen>(withoutCountdown).countdown, (Countdown{14, 14}));
}

// Un hub qui n'envoie pas `remaining_seconds` (ancien hub) : le bandeau seul, sans temps.
TEST(StatusBannerPresenterTest, WhoBuzzedHasNoCountdownWithoutRemainingSeconds)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_locked"}.WithParticipantName("Julien"), false, false, RetainedOpening);

    EXPECT_EQ(std::get<StatusBannerScreen>(screen).countdown, std::nullopt);
}

// Le temps de « À toi ! » (US-FW-012 CA-8) : `remaining_seconds` du `buzz_accepted`, le même que celui du `buzz_locked` des autres, tenu, sur le total de la question retenue.
TEST(StatusBannerPresenterTest, YourTurnCarriesTheHeldCountdownOfTheRemainingSecondsOnTheTotalOfTheRetainedQuestion)
{
    ScreenPresenter presenter;
    const SpeedOpeningScreen opening{"Question 3", "Titre", "Appuie sur le bouton rouge", Countdown{30, 30}};

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_accepted"}.WithRemainingSeconds(14), false, false, opening);

    EXPECT_EQ(std::get<StatusBannerScreen>(screen).countdown, (Countdown{14, 30}));
}

TEST(StatusBannerPresenterTest, YourTurnHasAFullRingWhenNoCountdownIsRetained)
{
    ScreenPresenter presenter;

    const ScreenModel withoutOpening = ScreenOf(presenter, HubMessage{"buzz_accepted"}.WithRemainingSeconds(14), false);
    const ScreenModel withoutCountdown = ScreenOf(presenter, HubMessage{"buzz_accepted"}.WithRemainingSeconds(14), false, false, RetainedOpening);

    EXPECT_EQ(std::get<StatusBannerScreen>(withoutOpening).countdown, (Countdown{14, 14}));
    EXPECT_EQ(std::get<StatusBannerScreen>(withoutCountdown).countdown, (Countdown{14, 14}));
}

// Un hub qui n'envoie pas `remaining_seconds` (ancien hub) : le bandeau seul, sans temps.
TEST(StatusBannerPresenterTest, YourTurnHasNoCountdownWithoutRemainingSeconds)
{
    ScreenPresenter presenter;
    const SpeedOpeningScreen opening{"Question 3", "Titre", "Appuie sur le bouton rouge", Countdown{30, 30}};

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_accepted"}, false, false, opening);

    EXPECT_EQ(std::get<StatusBannerScreen>(screen).countdown, std::nullopt);
}

TEST(StatusBannerPresenterTest, WhoBuzzedFallsBackOnTheAccountWithoutAParticipantName)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_locked"}.WithBuzzerUsername("quiz_buzzer_02"), false, false, RetainedOpening);

    const ScreenModel expected = StatusBannerScreen{"quiz_buzzer_02", " a buzzé", "Quel est le plus long fleuve de France ?", ""};
    EXPECT_EQ(expected, screen);
}

TEST(StatusBannerPresenterTest, WhoBuzzedWithoutARetainedTitlePresentsTheBannerAlone)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_locked"}.WithParticipantName("Julien"), false);

    const ScreenModel expected = StatusBannerScreen{"Julien", " a buzzé", "", ""};
    EXPECT_EQ(expected, screen);
}

// Né vert (contrat, décision #115) : le modèle porte le nom entier, même de 50 `W` ; la troncature se mesure à l'adaptateur, qui a la police (`StatusBannerText`).
TEST(StatusBannerPresenterTest, WhoBuzzedCarriesAVeryLongNameWholeForTheAdapterToTruncate)
{
    ScreenPresenter presenter;
    const std::string name(50, 'W');

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_locked"}.WithParticipantName(name), false);

    const ScreenModel expected = StatusBannerScreen{name, " a buzzé", "", ""};
    EXPECT_EQ(expected, screen);
}

TEST(StatusBannerPresenterTest, WhoBuzzedLeavesTheScreenUnchangedWithoutAParticipantNameNorAnAccount)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"buzz_locked"}, false, false, RetainedOpening);

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

// Sans saut (CA-5) : sous le bandeau du haut, le bandeau de 60 px, la zone du titre
// et le pied de 80 px remplissent la dalle de 800 x 480 px.
TEST(StatusBannerGeometryTest, TheBannerTheTitleZoneAndTheFooterFillThePanelUnderTheTopBar)
{
    const int panelHeight = BoardPanel.height;

    EXPECT_EQ(panelHeight, TopBar::Height + StatusBannerScreen::BannerHeight + StatusBannerScreen::TitleZoneHeight + StatusBannerScreen::FooterHeight);
}

// La coupure d'un écran de rapidité (US-FW-015 CA-2, US-FW-012 CA-5, décision #115) : le titre retenu est atténué dans la même zone de 800 × 280 px (y 120 à 400)
// que l'écran vivant, sous le bandeau du haut et le bandeau rouge, qui prend la place de l'en-tête : pas de saut.
TEST(DimmedScreenGeometryTest, TheDimmedTitleZoneRunsFromY120ToY400LikeTheLiveTitleZone)
{
    const int liveTitleTop = TopBar::Height + SpeedOpeningScreen::HeaderHeight;
    const int liveTitleBottom = liveTitleTop + SpeedOpeningScreen::TitleZoneHeight;

    const int dimmedTitleTop = ConnectionLostScreen::DimmedTop;
    const int dimmedTitleBottom = dimmedTitleTop + DimmedScreen::TitleZoneHeight;

    EXPECT_EQ(120, dimmedTitleTop);
    EXPECT_EQ(400, dimmedTitleBottom);
    EXPECT_EQ(liveTitleTop, dimmedTitleTop);
    EXPECT_EQ(liveTitleBottom, dimmedTitleBottom);
}

// La coupure d'un résultat de rapidité (US-FW-015 CA-2, US-FW-013 CA-11, décision #118 Q2) : la réponse attendue est atténuée seule, dans la zone de la réponse de l'écran vivant,
// qui commence à y 180 sous le bandeau du haut, le bandeau d'état et le libellé « Bonne réponse » ; elle reste sous le bandeau rouge, qui prend la place du bandeau d'état.
TEST(DimmedScreenGeometryTest, TheDimmedAnswerZoneStartsAtY180LikeTheLiveAnswerZoneUnderTheRedBanner)
{
    const int liveAnswerTop = TopBar::Height + SpeedResultScreen::BannerHeight + SpeedResultScreen::LabelHeight;

    const int dimmedAnswerTop = SpeedResultScreen::AnswerTop;

    EXPECT_EQ(180, dimmedAnswerTop);
    EXPECT_EQ(liveAnswerTop, dimmedAnswerTop);
    EXPECT_GE(dimmedAnswerTop, ConnectionLostScreen::DimmedTop);
}

// Le libellé « Bonne réponse » d'un résultat de rapidité se pose juste au-dessus du bloc de lignes de la réponse, comme dans la maquette (speed-06 à 08), pas dans une bande fixe loin d'elle.
// La réponse reste centrée dans sa zone (y 180 à 480, 300 px) : une ligne de 60 px commence à y 300, le libellé de 60 px à y 240 ; deux lignes de 128 px commencent à y 266, le libellé à y 206.
TEST(SpeedResultLabelPlacementTest, TheLabelSitsJustAboveAOneLineAnswerCenteredInItsZone)
{
    EXPECT_EQ(240, SpeedResultScreen::LabelTop(300, 60));
}

TEST(SpeedResultLabelPlacementTest, TheLabelSitsJustAboveATwoLineAnswerCenteredInItsZone)
{
    EXPECT_EQ(206, SpeedResultScreen::LabelTop(300, 128));
}

TEST(TopBarTest, ACutLinkKeepsTheName)
{
    const TopBar cut = TopBar::ForPlayer("Camille").WithLinkCut();

    EXPECT_EQ("Camille", cut.playerName);
    EXPECT_TRUE(cut.linkCut);
}

TEST(TopBarTest, ACutLinkIsNotTheLinkedTopBarOfTheSameName)
{
    EXPECT_FALSE(TopBar::ForPlayer("Camille") == TopBar::ForPlayer("Camille").WithLinkCut());
}

TEST(TopBarTest, TwoTopBarsOfDifferentNamesAreDifferent)
{
    EXPECT_FALSE(TopBar::ForPlayer("Camille") == TopBar::ForPlayer("Louis"));
}

// La couleur du joueur du bandeau (US-FW-009 CA-9) : celle du compte, posée à côté du nom.
TEST(TopBarTest, ATopBarCarriesThePlayerColorItIsGiven)
{
    const TopBar topBar = TopBar::ForPlayer("quiz_buzzer_02").WithPlayerColor(0x5B8DEFu);

    EXPECT_EQ(std::optional<uint32_t>{0x5B8DEFu}, topBar.playerColor);
    EXPECT_EQ("quiz_buzzer_02", topBar.playerName);
}

TEST(TopBarTest, TwoTopBarsOfDifferentPlayerColorsAreDifferent)
{
    EXPECT_FALSE(TopBar::ForPlayer("Camille").WithPlayerColor(0x5B8DEFu) == TopBar::ForPlayer("Camille").WithPlayerColor(0x7C5CF5u));
    EXPECT_FALSE(TopBar::ForPlayer("Camille").WithPlayerColor(0x5B8DEFu) == TopBar::ForPlayer("Camille"));
}

// Né vert (contrat) : deux joueurs du même nom sur deux comptes n'ont pas le même bandeau, même quand rien de dessiné ne les distingue.
TEST(TopBarTest, TwoTopBarsOfDifferentAccountsAreDifferent)
{
    EXPECT_FALSE(TopBar::ForAccount("un compte").WithPlayerName("Camille") == TopBar::ForAccount("un autre compte").WithPlayerName("Camille"));
}

// L'écran de coupure garde le bandeau du dernier nom (US-FW-009 CA-4) : sa pastille aussi.
TEST(TopBarTest, ACutLinkKeepsThePlayerColor)
{
    const TopBar cut = TopBar::ForPlayer("quiz_buzzer_02").WithPlayerColor(0x5B8DEFu).WithLinkCut();

    EXPECT_EQ(std::optional<uint32_t>{0x5B8DEFu}, cut.playerColor);
    EXPECT_TRUE(cut.linkCut);
}

// Un bandeau du haut montre un nom, une liaison et la couleur du joueur s'il en a une, rien d'autre (le compte qu'il retient n'est pas dessiné) : il n'a pas d'état « caché » (US-FW-009 CA-3 et CA-9, décision #73).
TEST(TopBarTest, ATopBarIsMadeOfAPlayerNameALinkStateAndAnOptionalPlayerColor)
{
    const TopBar linked{std::string("Camille")};
    const TopBar cut{std::string("Camille"), true};
    const TopBar colored{std::string("Camille"), false, 0x5B8DEFu};

    EXPECT_EQ(TopBar::ForPlayer("Camille"), linked);
    EXPECT_EQ(TopBar::ForPlayer("Camille").WithLinkCut(), cut);
    EXPECT_EQ(TopBar::ForPlayer("Camille").WithPlayerColor(0x5B8DEFu), colored);
    EXPECT_EQ(std::nullopt, linked.playerColor);
}

// `game_completed` (US-FW-018 CA-2, CA-3) : l'écran du podium, l'en-tête « Classement final » et les lignes du classement dans l'ordre du hub.
// Le rang affiché est celui du hub (ici une égalité, 1, 1, 3), pas la position ; le temps total n'est pas porté.
TEST(ScreenPresenterGameCompletedTest, PresentsThePodiumWithTheRowsOfTheRankingAsTheHubGaveThem)
{
    ScreenPresenter presenter;
    const HubMessage message = HubMessage{"game_completed"}.WithRanking({{1, "Camille", 195, 42000}, {1, "Louis", 195, 43000}, {3, "Inès", 0, 0}});

    const ScreenModel screen = ScreenOf(presenter, message, false);

    const ScreenModel expected = PodiumScreen{"Classement final", {{1, "Camille", 195}, {1, "Louis", 195}, {3, "Inès", 0}}};
    EXPECT_EQ(expected, screen);
}

// Le podium n'a que les trois premières lignes (US-FW-018 CA-2) : le maître du jeu donne le reste à voix haute.
TEST(ScreenPresenterGameCompletedTest, PresentsOnlyTheFirstThreeRowsOfALongerRanking)
{
    ScreenPresenter presenter;
    std::vector<RankingLine> ranking;
    for (int rank = 1; rank <= 10; ++rank)
        ranking.push_back({rank, "Joueur " + std::to_string(rank), 100 - rank, 1000 * rank});

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"game_completed"}.WithRanking(ranking), false);

    const ScreenModel expected = PodiumScreen{"Classement final", {{1, "Joueur 1", 99}, {2, "Joueur 2", 98}, {3, "Joueur 3", 97}}};
    EXPECT_EQ(expected, screen);
}

// Moins de trois lignes (US-FW-018 CA-4) : autant de marches que de lignes, rien de plus.
class ShortRankingTest : public ::testing::TestWithParam<size_t>
{
};

TEST_P(ShortRankingTest, PresentsAsManyRowsAsTheRankingHas)
{
    ScreenPresenter presenter;
    std::vector<RankingLine> ranking;
    std::vector<RankingRow> expectedRows;
    for (size_t i = 0; i < GetParam(); ++i)
    {
        const int rank = static_cast<int>(i) + 1;
        ranking.push_back({rank, "Joueur " + std::to_string(rank), 10 * rank, 0});
        expectedRows.push_back({rank, "Joueur " + std::to_string(rank), 10 * rank});
    }

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"game_completed"}.WithRanking(ranking), false);

    const ScreenModel expected = PodiumScreen{"Classement final", expectedRows};
    EXPECT_EQ(expected, screen);
}

INSTANTIATE_TEST_SUITE_P(OneAndTwoRows, ShortRankingTest, ::testing::Values(size_t{1}, size_t{2}));

// Le buzzer armé (MCQ non répondu, SPEED non buzzé) ou non, le podium est le même : seul le désarmement dépend du mode (US-FW-018 CA-6).
TEST(ScreenPresenterGameCompletedTest, PresentsThePodiumWhetherOrNotAQuestionIsArmed)
{
    ScreenPresenter presenter;
    const HubMessage message = HubMessage{"game_completed"}.WithRanking({{1, "Camille", 195, 42000}});

    EXPECT_EQ(ScreenOf(presenter, message, false), ScreenOf(presenter, message, true));
    EXPECT_TRUE(std::holds_alternative<PodiumScreen>(ScreenOf(presenter, message, true)));
}

// Un `game_completed` inexploitable (US-FW-018 CA-1, constat 5) laisse l'écran inchangé.
TEST(ScreenPresenterGameCompletedTest, LeavesTheScreenUnchangedWithoutUsableRanking)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"game_completed"}, false);

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

// Seul `game_completed` produit un podium : un autre message qui porterait un tableau `ranking` n'en produit pas (le classement intermédiaire a son écran, US-FW-017).
TEST(ScreenPresenterGameCompletedTest, AMessageOfAnotherTypeCarryingARankingDoesNotPresentThePodium)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"timer_tick"}.WithRanking({{1, "Camille", 195, 42000}}), false);

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

// `intermediate_ranking` (US-FW-017 CA-2, CA-3, décision #137 D1) : l'écran du classement, l'en-tête « Classement provisoire » et les lignes dans l'ordre du hub, le rang du hub (ici une égalité, 1, 1, 3), sans temps.
TEST(ScreenPresenterIntermediateRankingTest, PresentsTheRowsOfTheRankingAsTheHubGaveThem)
{
    ScreenPresenter presenter;
    const HubMessage message = HubMessage{"intermediate_ranking"}.WithRanking({{1, "Alice", 135, 83200}, {1, "Camille", 135, 83200}, {3, "Bob", 95, 124000}});

    const ScreenModel screen = ScreenOf(presenter, message, false);

    const ScreenModel expected = RankingScreen{"Classement provisoire", {{1, "Alice", 135}, {1, "Camille", 135}, {3, "Bob", 95}}};
    EXPECT_EQ(expected, screen);
}

// Un classement de `count` lignes, rangs 1 à `count`, chaque participant à son siège : « Joueur N », « quiz_buzzer_0N », 100 - N points.
static std::vector<RankingLine> SeatedRanking(int count)
{
    std::vector<RankingLine> ranking;
    for (int rank = 1; rank <= count; ++rank)
        ranking.push_back({rank, "Joueur " + std::to_string(rank), 100 - rank, 1000 * rank, "quiz_buzzer_" + std::to_string(rank)});
    return ranking;
}

static ScreenModel RankingScreenFor(const HubMessage &message, const std::string &buzzerUsername, bool questionArmed = false)
{
    return ScreenOf(ScreenPresenter{}, message, questionArmed, false, std::nullopt, "", buzzerUsername);
}

// Le buzzer reconnu hors des trois premières lignes (US-FW-017 CA-4, CA-7 : 4e, 8e, 10e) : sa ligne, avec le rang du hub, son nom et son score, est ajoutée sous les trois premières.
class RecognizedBelowThePodiumTest : public ::testing::TestWithParam<int>
{
};

TEST_P(RecognizedBelowThePodiumTest, AddsTheRowOfTheBuzzerUnderTheFirstThree)
{
    const int place = GetParam();
    const HubMessage message = HubMessage{"intermediate_ranking"}.WithRanking(SeatedRanking(10));

    const ScreenModel screen = RankingScreenFor(message, "quiz_buzzer_" + std::to_string(place));

    const ScreenModel expected = RankingScreen{"Classement provisoire", {{1, "Joueur 1", 99}, {2, "Joueur 2", 98}, {3, "Joueur 3", 97}},
                                               RankingRow{place, "Joueur " + std::to_string(place), 100 - place}};
    EXPECT_EQ(expected, screen);
}

INSTANTIATE_TEST_SUITE_P(FourthEighthAndTenth, RecognizedBelowThePodiumTest, ::testing::Values(4, 8, 10));

// Le buzzer sur le podium (l'une des trois premières lignes porte son `buzzer_username`) : aucune ligne de plus (US-FW-017 CA-4). Né vert (contrat).
class RecognizedOnThePodiumTest : public ::testing::TestWithParam<int>
{
};

TEST_P(RecognizedOnThePodiumTest, AddsNoRow)
{
    const HubMessage message = HubMessage{"intermediate_ranking"}.WithRanking(SeatedRanking(10));

    const ScreenModel screen = RankingScreenFor(message, "quiz_buzzer_" + std::to_string(GetParam()));

    const ScreenModel expected = RankingScreen{"Classement provisoire", {{1, "Joueur 1", 99}, {2, "Joueur 2", 98}, {3, "Joueur 3", 97}}};
    EXPECT_EQ(expected, screen);
}

INSTANTIATE_TEST_SUITE_P(FirstSecondAndThird, RecognizedOnThePodiumTest, ::testing::Values(1, 2, 3));

// Un ex æquo à la 3e place avec une 4e ligne du même rang ne change rien : seules les trois premières lignes reçues sont le podium, le rang du hub est repris tel quel (US-FW-017 CA-4, CA-7). Né vert (contrat).
TEST(ScreenPresenterIntermediateRankingTest, ATieOnThirdPlaceKeepsTheRanksOfTheHubAndTheFourthLineIsBelowThePodium)
{
    const HubMessage message = HubMessage{"intermediate_ranking"}.WithRanking({{1, "Alice", 50, 1, "a"}, {2, "Bob", 40, 1, "b"}, {3, "Chloé", 30, 1, "c"}, {3, "David", 30, 1, "d"}});

    const ScreenModel screen = RankingScreenFor(message, "d");

    const ScreenModel expected = RankingScreen{"Classement provisoire", {{1, "Alice", 50}, {2, "Bob", 40}, {3, "Chloé", 30}}, RankingRow{3, "David", 30}};
    EXPECT_EQ(expected, screen);
}

// Moins de trois lignes (US-FW-017 CA-7) : autant de lignes que de participants, sans ligne vide, et la ligne du buzzer qui y figure n'est pas ajoutée. Né vert (contrat).
class ShortIntermediateRankingTest : public ::testing::TestWithParam<int>
{
};

TEST_P(ShortIntermediateRankingTest, PresentsAsManyRowsAsTheRankingHasWithoutAnExtraRow)
{
    const int count = GetParam();
    const HubMessage message = HubMessage{"intermediate_ranking"}.WithRanking(SeatedRanking(count));

    const ScreenModel screen = RankingScreenFor(message, "quiz_buzzer_" + std::to_string(count));

    std::vector<RankingRow> expectedRows;
    for (int rank = 1; rank <= count; ++rank)
        expectedRows.push_back({rank, "Joueur " + std::to_string(rank), 100 - rank});
    EXPECT_EQ((ScreenModel{RankingScreen{"Classement provisoire", expectedRows}}), screen);
}

INSTANTIATE_TEST_SUITE_P(OneTwoAndThreeRows, ShortIntermediateRankingTest, ::testing::Values(1, 2, 3));

// Un buzzer sans siège ou sans identité retenue (US-FW-017 CA-8) : trois lignes seules, aucune ligne de plus, aucune erreur. Né vert (contrat).
// Aucune ligne ne porte son `username`, ou toutes sont à `null` (participants sans siège), ou aucun `username` n'est retenu : une ligne sans siège ne reconnaît jamais un `username` vide.
class BuzzerWithoutSeatTest : public ::testing::TestWithParam<std::tuple<bool, std::string>>
{
};

TEST_P(BuzzerWithoutSeatTest, PresentsTheFirstThreeRowsOnly)
{
    const bool everyoneSeated = std::get<0>(GetParam());
    std::vector<RankingLine> ranking = SeatedRanking(6);
    if (!everyoneSeated)
        for (RankingLine &line : ranking)
            line.buzzerUsername = std::nullopt;

    const ScreenModel screen = RankingScreenFor(HubMessage{"intermediate_ranking"}.WithRanking(ranking), std::get<1>(GetParam()));

    const ScreenModel expected = RankingScreen{"Classement provisoire", {{1, "Joueur 1", 99}, {2, "Joueur 2", 98}, {3, "Joueur 3", 97}}};
    EXPECT_EQ(expected, screen);
}

INSTANTIATE_TEST_SUITE_P(
    NobodyMatches,
    BuzzerWithoutSeatTest,
    ::testing::Values(
        std::make_tuple(true, std::string{"quiz_buzzer_11"}),  // connecté après le démarrage : aucune ligne
        std::make_tuple(true, std::string{""}),                // aucun `username` retenu, tous les participants assis
        std::make_tuple(false, std::string{"quiz_buzzer_4"}),  // tous sans siège
        std::make_tuple(false, std::string{""})));             // tous sans siège et aucun `username` retenu

// La comparaison est exacte, sans normalisation : la casse, un espace en trop, un préfixe ne reconnaissent pas le buzzer (US-FW-017 CA-4). Né vert (contrat).
class NotExactlyTheSameUsernameTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(NotExactlyTheSameUsernameTest, DoesNotRecognizeTheBuzzer)
{
    const HubMessage message = HubMessage{"intermediate_ranking"}.WithRanking(SeatedRanking(6));

    const ScreenModel screen = RankingScreenFor(message, GetParam());

    EXPECT_FALSE(std::get<RankingScreen>(screen).buzzerRow.has_value());
}

INSTANTIATE_TEST_SUITE_P(EachWayOfBeingAlmostTheSame, NotExactlyTheSameUsernameTest, ::testing::Values(std::string{"QUIZ_BUZZER_4"}, std::string{"quiz_buzzer_4 "}, std::string{" quiz_buzzer_4"}, std::string{"quiz_buzzer_"}));

// Le buzzer reconnu hors des trois marches (US-FW-018 CA-2) : un ex æquo de la 3e place au-delà de la 3e ligne, ou tout joueur sous le podium, garde sa ligne (rang du hub, nom, score) dans la bande du bas.
static ScreenModel PodiumScreenFor(const std::vector<RankingLine> &ranking, const std::string &buzzerUsername)
{
    return ScreenOf(ScreenPresenter{}, HubMessage{"game_completed"}.WithRanking(ranking), false, false, std::nullopt, "", buzzerUsername);
}

TEST(ScreenPresenterGameCompletedTest, ATiedPlayerBeyondThirdPlaceKeepsTheirRowUnderTheFirstThree)
{
    const std::vector<RankingLine> ranking = {{1, "Alice", 50, 1, "a"}, {2, "Bob", 40, 1, "b"}, {3, "Chloé", 30, 1, "c"}, {3, "David", 30, 1, "d"}, {3, "Éva", 30, 1, "e"}};

    const ScreenModel screen = PodiumScreenFor(ranking, "e");

    const ScreenModel expected = PodiumScreen{"Classement final", {{1, "Alice", 50}, {2, "Bob", 40}, {3, "Chloé", 30}}, RankingRow{3, "Éva", 30}};
    EXPECT_EQ(expected, screen);
}

class PodiumBuzzerBelowTheStepsTest : public ::testing::TestWithParam<int>
{
};

TEST_P(PodiumBuzzerBelowTheStepsTest, AnyPlayerBelowTheThirdLineKeepsTheirRow)
{
    const int place = GetParam();

    const ScreenModel screen = PodiumScreenFor(SeatedRanking(10), "quiz_buzzer_" + std::to_string(place));

    const ScreenModel expected = PodiumScreen{"Classement final", {{1, "Joueur 1", 99}, {2, "Joueur 2", 98}, {3, "Joueur 3", 97}}, RankingRow{place, "Joueur " + std::to_string(place), 100 - place}};
    EXPECT_EQ(expected, screen);
}

INSTANTIATE_TEST_SUITE_P(FourthEighthAndTenth, PodiumBuzzerBelowTheStepsTest, ::testing::Values(4, 8, 10));

// Le buzzer sur l'une des trois marches, inconnu ou sans siège : aucune ligne de plus, la bande du bas reste vide.
class PodiumWithoutBuzzerRowTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(PodiumWithoutBuzzerRowTest, AddsNoRow)
{
    const ScreenModel screen = PodiumScreenFor(SeatedRanking(6), GetParam());

    EXPECT_FALSE(std::get<PodiumScreen>(screen).buzzerRow.has_value());
}

INSTANTIATE_TEST_SUITE_P(OnTheStepsOrNotInTheRanking, PodiumWithoutBuzzerRowTest, ::testing::Values(std::string{"quiz_buzzer_1"}, std::string{"quiz_buzzer_3"}, std::string{"quiz_buzzer_11"}, std::string{""}));

// Un `intermediate_ranking` inexploitable (US-FW-017 CA-1) laisse l'écran inchangé. Né vert (contrat).
TEST(ScreenPresenterIntermediateRankingTest, LeavesTheScreenUnchangedWithoutUsableRanking)
{
    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, RankingScreenFor(HubMessage{"intermediate_ranking"}, "quiz_buzzer_1"));
}

// Le buzzer armé (MCQ non répondu, SPEED non buzzé) ignore `intermediate_ranking` en entier (US-FW-017 CA-5, décision #5) : l'état armé est lu avant le message, comme pour `question_choices`.
TEST(ScreenPresenterIntermediateRankingTest, AnArmedBuzzerLeavesTheScreenUnchanged)
{
    const HubMessage message = HubMessage{"intermediate_ranking"}.WithRanking(SeatedRanking(6));

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, RankingScreenFor(message, "quiz_buzzer_5", true));
    EXPECT_TRUE(std::holds_alternative<RankingScreen>(RankingScreenFor(message, "quiz_buzzer_5", false)));
}

// `game_started` (US-FW-019 CA-3) : D5 porte le nom du quiz tel que reçu et « N questions », N venant du hub ; rien d'autre (ni numéro de partie, ni nombre de joueurs).
TEST(ScreenPresenterGameStartedTest, PresentsTheQuizNameAndItsQuestionCountAsTheHubGaveThem)
{
    ScreenPresenter presenter;
    const HubMessage message = HubMessage{"game_started"}.WithQuizName("Culture générale saison 1").WithQuestionCount(12);

    const ScreenModel screen = ScreenOf(presenter, message, false);

    const ScreenModel expected = GameIntroScreen{"Culture générale saison 1", "12 questions"};
    EXPECT_EQ(expected, screen);
}

// Un `game_started` inexploitable (US-FW-019 CA-2) laisse l'écran inchangé : sans nom, sans nombre de questions, sans rien. Né vert (contrat) : chaque garde de `ScreenPresenter` est muté dans la PR.
TEST(ScreenPresenterGameStartedTest, LeavesTheScreenUnchangedWithoutAQuizNameOrWithoutAQuestionCount)
{
    ScreenPresenter presenter;
    const ScreenModel unchanged = ScreenUnchanged{};

    EXPECT_EQ(unchanged, ScreenOf(presenter, HubMessage{"game_started"}, false));
    EXPECT_EQ(unchanged, ScreenOf(presenter, HubMessage{"game_started"}.WithQuizName("Quiz"), false));
    EXPECT_EQ(unchanged, ScreenOf(presenter, HubMessage{"game_started"}.WithQuestionCount(12), false));
}

// Le buzzer armé (MCQ non répondu, SPEED non buzzé) ou non, D5 est le même (US-FW-019 CA-4) : seul le désarmement dépend du mode. Né vert.
TEST(ScreenPresenterGameStartedTest, PresentsTheGameIntroWhetherOrNotAQuestionIsArmed)
{
    ScreenPresenter presenter;
    const HubMessage message = HubMessage{"game_started"}.WithQuizName("Quiz").WithQuestionCount(10);

    EXPECT_EQ(ScreenOf(presenter, message, false), ScreenOf(presenter, message, true));
    EXPECT_TRUE(std::holds_alternative<GameIntroScreen>(ScreenOf(presenter, message, true)));
}

// Seul `game_started` produit D5 : un autre message qui porterait les mêmes champs n'en produit pas. Né vert.
TEST(ScreenPresenterGameStartedTest, AMessageOfAnotherTypeCarryingTheSameFieldsDoesNotPresentTheGameIntro)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"timer_tick"}.WithQuizName("Quiz").WithQuestionCount(10), false);

    EXPECT_FALSE(std::holds_alternative<GameIntroScreen>(screen));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

TEST(ScreenPresenterConnectionLostTest, SaysTheReconnectionIsInProgressWithoutNumberingIt)
{
    ScreenPresenter presenter;

    const ScreenModel screen = presenter.ScreenForConnectionLost();

    EXPECT_EQ(std::get<ConnectionLostScreen>(screen).title, "Connexion perdue");
    EXPECT_EQ(std::get<ConnectionLostScreen>(screen).status, "Reconnexion…");
}

TEST(ScreenPresenterConnectionLostTest, LeavesTheDimmedScreenToTheRetainedOne)
{
    ScreenPresenter presenter;

    const ConnectionLostScreen screen = std::get<ConnectionLostScreen>(presenter.ScreenForConnectionLost());

    EXPECT_EQ(DimmedScreen{}, screen.dimmed);
}

// L'écran « Écoute bien ! » (US-FW-020 CA-2, décision #256) : un `question_media` exploitable de type `sound`, reçu par un buzzer Inerte, remplace l'écran par la pile des attentes (anneau, symbole, titre, sous-titre) :
// le haut-parleur, « Écoute bien ! » puis « Question N » (N = `question_index` + 1).
class QuestionSoundScreenTest : public ::testing::TestWithParam<std::pair<int, std::string>>
{
};

TEST_P(QuestionSoundScreenTest, PresentsTheListenScreenWithTheNumberOfTheQuestion)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_media"}.WithQuestionIndex(GetParam().first).WithMedia("sound").WithUrl("http://hub/media/q.wav"), false);

    EXPECT_EQ((ScreenModel{WaitingScreen{"Écoute bien !", GetParam().second, WaitingSymbol::Kind::Speaker}}), screen);
}

INSTANTIATE_TEST_SUITE_P(FirstAndLastQuestions, QuestionSoundScreenTest, ::testing::Values(std::make_pair(0, std::string{"Question 1"}), std::make_pair(2, std::string{"Question 3"}), std::make_pair(99, std::string{"Question 100"})));

// US-FW-020 CA-4 : un buzzer armé ignore le message en entier, l'écran de la question reste.
TEST(ScreenPresenterQuestionMediaTest, LeavesTheScreenUnchangedForAnArmedBuzzer)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_media"}.WithQuestionIndex(2).WithMedia("sound").WithUrl("http://hub/media/q.wav"), true);

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

// US-FW-020 CA-3 : la photo d'une question remplace l'écran aussitôt par l'attente d'une ligne, « Question N » (N = `question_index` + 1), avant tout téléchargement.
class QuestionImageScreenTest : public ::testing::TestWithParam<std::pair<int, std::string>>
{
};

TEST_P(QuestionImageScreenTest, PresentsTheWaitWithTheNumberOfTheQuestion)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_media"}.WithQuestionIndex(GetParam().first).WithMedia("image").WithUrl("http://hub/media/q.jpg"), false);

    EXPECT_EQ((ScreenModel{TextScreen{GetParam().second}}), screen);
}

INSTANTIATE_TEST_SUITE_P(FirstAndLastQuestions, QuestionImageScreenTest, ::testing::Values(std::make_pair(0, std::string{"Question 1"}), std::make_pair(2, std::string{"Question 3"}), std::make_pair(99, std::string{"Question 100"})));

// US-FW-020 CA-4 : un buzzer armé ignore la photo en entier, l'écran de la question reste.
TEST(ScreenPresenterQuestionMediaTest, LeavesTheScreenUnchangedForAnImageToAnArmedBuzzer)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_media"}.WithQuestionIndex(2).WithMedia("image").WithUrl("http://hub/media/q.jpg"), true);

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

// Sans numéro de question, aucun « Question N » à écrire : l'écran reste.
TEST(ScreenPresenterQuestionMediaTest, LeavesTheScreenUnchangedForAnImageWithoutAQuestionNumber)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_media"}.WithMedia("image").WithUrl("http://hub/media/q.jpg"), false);

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}

// Sans numéro de question, aucun « Question N » à écrire : l'écran reste, comme pour `question_title` (US-FW-011 CA-1).
TEST(ScreenPresenterQuestionMediaTest, LeavesTheScreenUnchangedForASoundWithoutAQuestionNumber)
{
    ScreenPresenter presenter;

    const ScreenModel screen = ScreenOf(presenter, HubMessage{"question_media"}.WithMedia("sound").WithUrl("http://hub/media/q.wav"), false);

    EXPECT_EQ(ScreenModel{ScreenUnchanged{}}, screen);
}
