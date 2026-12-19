#include <gtest/gtest.h>
#include "ColoredText.h"
#include "DisplayState.h"
#include "Palette.h"

TEST(DisplayStateTest, TheWaitForTheGameMasterHasATitleAndASubtitle)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.WaitingForGameMasterTitle(), "En attente du maître du jeu");
    EXPECT_EQ(displayState.WaitingForGameMasterSubtitle(), "La partie va bientôt commencer");
}

// D5 (US-FW-019 CA-3) : « N questions », le nombre du hub tel quel (au moins dix : US-008 CA-1).
TEST(DisplayStateTest, TheGameIntroCountsTheQuestionsOfTheHub)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.QuestionCountLabel(12), "12 questions");
    EXPECT_EQ(displayState.QuestionCountLabel(10), "10 questions");
}

// D5 (US-FW-019 CA-3, décision #155) : une seule question s'écrit au singulier.
TEST(DisplayStateTest, TheGameIntroWritesASingleQuestionInTheSingular)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.QuestionCountLabel(1), "1 question");
}

// Les deux côtés de la borne du singulier (décision #155) : le pluriel dès deux, et zéro, jamais envoyé par le hub, garde « 0 questions ».
TEST(DisplayStateTest, TheGameIntroWritesTheQuestionsInThePluralOnEitherSideOfOne)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.QuestionCountLabel(2), "2 questions");
    EXPECT_EQ(displayState.QuestionCountLabel(0), "0 questions");
}

TEST(DisplayStateTest, TheGameResumedHasATitleAndASubtitle)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.GameResumedTitle(), "Partie en cours");
    EXPECT_EQ(displayState.GameResumedSubtitle(), "En attente d’une question");
}

TEST(DisplayStateTest, QuestionChoicesShouldGiveOneZoneTextPerChoice)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_choices"}.WithChoices({"Paris", "Lyon", "Nice", "Lille"});
    EXPECT_EQ(displayState.ZoneTextsFor(message),
              (std::vector<std::string>{"Paris", "Lyon", "Nice", "Lille"}));
}

// US-FW-008 CA-9, US-FW-011 CA-2 : la lettre est dans la pastille (`ZoneStyle`), le texte de la zone est la proposition telle quelle, sans préfixe « A : ».
TEST(DisplayStateTest, QuestionChoicesShouldKeepEachChoiceAsTheHubSentItWithoutALetterPrefix)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_choices"}.WithChoices({"1789", "1792", "1804", "1815"});
    EXPECT_EQ(displayState.ZoneTextsFor(message),
              (std::vector<std::string>{"1789", "1792", "1804", "1815"}));
}

TEST(DisplayStateTest, AMessageOtherThanQuestionChoicesShouldGiveNoZoneText)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"auth_success"}.WithChoices({"Paris", "Lyon", "Nice", "Lille"});
    EXPECT_TRUE(displayState.ZoneTextsFor(message).empty());
}

TEST(DisplayStateTest, QuestionChoicesWithoutChoicesShouldGiveNoZoneText)
{
    DisplayState displayState;
    EXPECT_TRUE(displayState.ZoneTextsFor(HubMessage{"question_choices"}).empty());
}

TEST(DisplayStateTest, BuzzSentShouldDisplayBuzzEnvoyeOnScreen)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.BuzzSentHeaderText(), "Buzz envoyé");
}

// Le bandeau d'état de la rapidité (US-FW-012 CA-8 et CA-9, décision #115) : `DisplayState` dit qui a buzzé et porte les trois textes ; le bandeau lui-même est un modèle d'écran.
TEST(DisplayStateTest, WhoBuzzedIsTheParticipantNameRatherThanTheAccount)
{
    DisplayState displayState;
    const HubMessage message = HubMessage{"buzz_locked"}.WithBuzzerUsername("quiz_buzzer_02").WithParticipantName("Julien");

    EXPECT_TRUE(displayState.HasWhoBuzzed(message));
    EXPECT_EQ(displayState.WhoBuzzed(message), "Julien");
}

TEST(DisplayStateTest, WhoBuzzedFallsBackOnTheAccountWithoutAParticipantName)
{
    DisplayState displayState;
    const HubMessage message = HubMessage{"buzz_locked"}.WithBuzzerUsername("Alice");

    EXPECT_TRUE(displayState.HasWhoBuzzed(message));
    EXPECT_EQ(displayState.WhoBuzzed(message), "Alice");
}

// Lettre du CA-9 : seul un `participant_name` absent ou non textuel (donc non lu) donne le repli ; un nom textuel mais vide est gardé tel quel (constat reporté).
TEST(DisplayStateTest, WhoBuzzedIsAnEmptyParticipantNameAsIsWithoutFallingBackOnTheAccount)
{
    DisplayState displayState;
    const HubMessage message = HubMessage{"buzz_locked"}.WithBuzzerUsername("quiz_buzzer_02").WithParticipantName("");

    EXPECT_TRUE(displayState.HasWhoBuzzed(message));
    EXPECT_EQ(displayState.WhoBuzzed(message), "");
}

TEST(DisplayStateTest, NobodyBuzzedWithoutAParticipantNameNorAnAccount)
{
    DisplayState displayState;

    EXPECT_FALSE(displayState.HasWhoBuzzed(HubMessage{"buzz_locked"}));
}

TEST(DisplayStateTest, TheStatusBannerSaysWhoseTurnItIsAndThatSomeoneBuzzed)
{
    DisplayState displayState;

    EXPECT_EQ(displayState.YourTurnText(), "À toi !");
    EXPECT_EQ(displayState.BuzzedSuffix(), " a buzzé");
}

TEST(DisplayStateTest, TheFooterOfYourTurnTellsToAnswerAloud)
{
    DisplayState displayState;

    EXPECT_EQ(displayState.AnswerAloudFooter(), "Réponds à voix haute");
}

TEST(DisplayStateTest, TimerTickWithRemainingSecondsShouldHaveNoTextToDisplay)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.LcdTextFor(HubMessage{"timer_tick"}.WithRemainingSeconds(25)), "");
}

TEST(DisplayStateTest, TimerTickWithoutRemainingSecondsShouldHaveNoTextToDisplay)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.LcdTextFor(HubMessage{"timer_tick"}), "");
}

// US-FW-011 CA-1, US-FW-008 CA-6 (décision #129 S6) : « Question N » est la pastille, séparée du titre ; le titre n'est plus précédé de « Question N : ».
TEST(DisplayStateTest, QuestionTitleShouldGiveTheQuestionNumberForTheBadgeAndTheTitleSeparately)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_title"}.WithQuestionIndex(0).WithTitle("Quelle est la capitale de la France ?");
    EXPECT_TRUE(displayState.HasQuestionTitle(message));
    EXPECT_EQ(displayState.QuestionTitleLabelFor(message), "Question 1");
    EXPECT_EQ(message.Title(), "Quelle est la capitale de la France ?");
    EXPECT_EQ(displayState.LcdTextFor(message), "");
}

TEST(DisplayStateTest, QuestionTitleShouldNumberTheQuestionFromItsIndexPlusOne)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_title"}.WithQuestionIndex(4).WithTitle("Quel fleuve traverse Lisbonne ?");
    EXPECT_EQ(displayState.QuestionTitleLabelFor(message), "Question 5");
}

TEST(DisplayStateTest, QuestionTitleWithoutQuestionIndexShouldHaveNothingToDisplay)
{
    DisplayState displayState;
    EXPECT_FALSE(displayState.HasQuestionTitle(HubMessage{"question_title"}.WithTitle("Quel fleuve traverse Lisbonne ?")));
}

TEST(DisplayStateTest, QuestionTitleWithoutTitleShouldHaveNothingToDisplay)
{
    DisplayState displayState;
    EXPECT_FALSE(displayState.HasQuestionTitle(HubMessage{"question_title"}.WithQuestionIndex(0)));
    EXPECT_FALSE(displayState.HasQuestionTitle(HubMessage{"question_title"}.WithQuestionIndex(0).WithTitle("")));
}

TEST(DisplayStateTest, AMessageOtherThanQuestionTitleShouldHaveNoQuestionTitle)
{
    DisplayState displayState;
    EXPECT_FALSE(displayState.HasQuestionTitle(HubMessage{"question_open"}.WithQuestionIndex(0).WithTitle("Capitale ?")));
}

TEST(DisplayStateTest, QuestionChoicesHeaderShouldNumberTheQuestionFromItsIndexPlusOne)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_choices"}.WithQuestionIndex(4);
    EXPECT_EQ(displayState.QuestionHeaderFor(message), "Question 5");
}

TEST(DisplayStateTest, QuestionChoicesHeaderOfTheFirstQuestionShouldBeNumberedOne)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.QuestionHeaderFor(HubMessage{"question_choices"}.WithQuestionIndex(0)), "Question 1");
}

TEST(DisplayStateTest, QuestionChoicesHeaderWithoutQuestionIndexShouldHaveNoNumber)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.QuestionHeaderFor(HubMessage{"question_choices"}), "Question");
}

TEST(DisplayStateTest, McqQuestionResultShouldDisplayTheCorrectAndThePlayerAnswerOnScreen)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B").WithPlayerAnswer("C");
    EXPECT_EQ(displayState.LcdTextFor(message),
              (ColoredText{{"Bonne réponse : ", Palette::White}, {"B", Palette::Gold}, {"\nVotre réponse : ", Palette::White}, {"C", Palette::Pink}}));
}

TEST(DisplayStateTest, McqQuestionResultWithoutPlayerAnswerShouldDisplayOnlyTheCorrectAnswer)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B");
    EXPECT_EQ(displayState.LcdTextFor(message), (ColoredText{{"Bonne réponse : ", Palette::White}, {"B", Palette::Gold}}));
}

// US-FW-013 CA-2, maquettes qcm-06 et qcm-07 : la lettre du joueur est en or quand il a bon, en rose quand il a faux.
TEST(DisplayStateTest, TheRightPlayerAnswerIsGoldInTheHeaderAndInTheTextWithoutProposals)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B").WithPlayerAnswer("B");
    EXPECT_EQ(displayState.McqResultHeaderFor(message),
              (ColoredText{{"Bonne réponse : ", Palette::White}, {"B", Palette::Gold}, {" · Votre réponse : ", Palette::White}, {"B", Palette::Gold}}));
    EXPECT_EQ(displayState.LcdTextFor(message),
              (ColoredText{{"Bonne réponse : ", Palette::White}, {"B", Palette::Gold}, {"\nVotre réponse : ", Palette::White}, {"B", Palette::Gold}}));
}

// US-FW-013 CA-2 : l'en-tête d'un résultat MCQ tient sur une seule ligne, les deux réponses séparées par « · ».
TEST(DisplayStateTest, McqResultHeaderShouldPutTheCorrectAndThePlayerAnswerOnOneLine)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B").WithPlayerAnswer("C");
    // Décision #129 S3 : la bonne réponse en or, celle du joueur en rose, le reste en blanc.
    EXPECT_EQ(displayState.McqResultHeaderFor(message),
              (ColoredText{{"Bonne réponse : ", Palette::White}, {"B", Palette::Gold}, {" · Votre réponse : ", Palette::White}, {"C", Palette::Pink}}));
}

// US-FW-013 CA-2 : sans `player_answer` (absent, `null` ou non textuel : le message n'en porte alors aucun), « Bonne réponse : B » seul.
TEST(DisplayStateTest, McqResultHeaderWithoutPlayerAnswerShouldHoldOnlyTheCorrectAnswer)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B");
    EXPECT_EQ(displayState.McqResultHeaderFor(message), (ColoredText{{"Bonne réponse : ", Palette::White}, {"B", Palette::Gold}}));
}

// Seul un résultat MCQ (US-FW-013 CA-1) a cet en-tête : un résultat SPEED, un résultat sans bonne réponse et tout autre message n'en ont pas.
TEST(DisplayStateTest, McqResultHeaderOfASpeedResultShouldBeEmpty)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(true);
    EXPECT_EQ(displayState.McqResultHeaderFor(message), "");
}

TEST(DisplayStateTest, McqResultHeaderOfAResultWithoutCorrectAnswerShouldBeEmpty)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.McqResultHeaderFor(HubMessage{"question_result"}.WithPlayerAnswer("C")), "");
}

TEST(DisplayStateTest, McqResultHeaderOfAMessageOtherThanQuestionResultShouldBeEmpty)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.McqResultHeaderFor(HubMessage{"auth_success"}.WithCorrectAnswer("B")), "");
}

// US-FW-013 CA-7 à CA-9, CA-11 : le texte du bandeau d'état d'un résultat SPEED. « Validé · +N pts » quand `correct` est vrai et que `points_earned` est un entier d'au moins 1, « Validé » seul sinon ;
// « Raté » si ce buzzer a buzzé (US-FW-012 CA-7), « Question terminée » sinon. Les tests passent l'état « ce buzzer a buzzé » en second argument de `SpeedResultBannerFor` ; `SpeedResult` ne fait que fabriquer le message.
static HubMessage SpeedResult(bool correct)
{
    return HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(correct);
}

TEST(DisplayStateTest, SpeedResultThatIsCorrectShowsValideAndItsPointsInTheBanner)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.SpeedResultBannerFor(SpeedResult(true).WithPointsEarned(10), false), "Validé · +10 pts");
}

// Décision #129 S1 : le verdict dit au dessin quel bandeau peindre ; il suit la même règle que le texte (`correct: true` fait foi, « a buzzé » ne se lit que sur un `correct` faux).
TEST(DisplayStateTest, TheVerdictOfACorrectSpeedResultIsValidatedWhateverTheBuzzerDid)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.SpeedVerdictFor(SpeedResult(true), true), SpeedVerdict::Validated);
    EXPECT_EQ(displayState.SpeedVerdictFor(SpeedResult(true), false), SpeedVerdict::Validated);
}

TEST(DisplayStateTest, TheVerdictOfANotCorrectSpeedResultIsMissedWhenTheBuzzerBuzzed)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.SpeedVerdictFor(SpeedResult(false), true), SpeedVerdict::Missed);
}

TEST(DisplayStateTest, TheVerdictOfANotCorrectSpeedResultIsOverWhenTheBuzzerDidNotBuzz)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.SpeedVerdictFor(SpeedResult(false), false), SpeedVerdict::Over);
}

class SpeedResultPointsTest : public ::testing::TestWithParam<std::pair<int, std::string>>
{
};

TEST_P(SpeedResultPointsTest, TheBannerOfACorrectResultShowsThePointsOnlyFromOnePoint)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.SpeedResultBannerFor(SpeedResult(true).WithPointsEarned(GetParam().first), false), GetParam().second);
}

INSTANTIATE_TEST_SUITE_P(
    EitherSideOfTheBound,
    SpeedResultPointsTest,
    ::testing::Values(std::make_pair(1, std::string("Validé · +1 pts")), std::make_pair(2, std::string("Validé · +2 pts")), std::make_pair(0, std::string("Validé")),
                      std::make_pair(-3, std::string("Validé")), std::make_pair(2147483647, std::string("Validé · +2147483647 pts"))));

TEST(DisplayStateTest, SpeedResultThatIsCorrectWithoutPointsShowsValideAlone)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.SpeedResultBannerFor(SpeedResult(true), false), "Validé");
}

// Verrou de la règle « `correct: true` fait foi » (US-FW-013 CA-7) : l'état « a buzzé » n'est pas lu.
class SpeedResultThatIsCorrectTest : public ::testing::TestWithParam<bool>
{
};

TEST_P(SpeedResultThatIsCorrectTest, TheBannerIsValideWhateverTheBuzzerDid)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.SpeedResultBannerFor(SpeedResult(true).WithPointsEarned(10), GetParam()), "Validé · +10 pts");
}

INSTANTIATE_TEST_SUITE_P(
    BuzzedOrNot,
    SpeedResultThatIsCorrectTest,
    ::testing::Values(true, false));

TEST(DisplayStateTest, SpeedResultThatIsNotCorrectShowsRateInTheBannerWhenTheBuzzerBuzzed)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.SpeedResultBannerFor(SpeedResult(false), true), "Raté");
}

TEST(DisplayStateTest, SpeedResultThatIsNotCorrectShowsQuestionTermineeInTheBannerWhenTheBuzzerDidNotBuzz)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.SpeedResultBannerFor(SpeedResult(false), false), "Question terminée");
}

// CA-8, CA-9 : ni gain ni perte quand `correct` est faux, même si le hub envoie `points_earned`.
class SpeedResultThatIsNotCorrectTest : public ::testing::TestWithParam<bool>
{
};

TEST_P(SpeedResultThatIsNotCorrectTest, TheBannerShowsNoPointsEvenWhenThePointsAreSent)
{
    DisplayState displayState;
    const std::string banner = displayState.SpeedResultBannerFor(SpeedResult(false).WithPointsEarned(10), GetParam());
    EXPECT_EQ(banner.find("pts"), std::string::npos) << banner;
    EXPECT_EQ(banner.find('+'), std::string::npos) << banner;
}

INSTANTIATE_TEST_SUITE_P(
    BuzzedOrNot,
    SpeedResultThatIsNotCorrectTest,
    ::testing::Values(true, false));

TEST(DisplayStateTest, TheAnswerLabelOfASpeedResultIsBonneReponse)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.AnswerLabel(), "Bonne réponse");
}

// CA-1, CA-10 : seul un `question_result` à `correct_answer` textuel autre qu'une lettre de A à D et à `correct` booléen est un résultat SPEED ; tout autre message laisse le bandeau vide.
TEST(DisplayStateTest, SpeedResultIsRecognizedFromItsContent)
{
    DisplayState displayState;
    EXPECT_TRUE(displayState.IsSpeedResult(SpeedResult(true)));
    EXPECT_TRUE(displayState.IsSpeedResult(SpeedResult(false)));
}

TEST(DisplayStateTest, SpeedResultWhoseAnswerStartsWithAChoiceLetterIsStillASpeedResult)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("Berlin").WithCorrect(true);
    EXPECT_TRUE(displayState.IsSpeedResult(message));
    EXPECT_EQ(displayState.SpeedResultBannerFor(message, false), "Validé");
}

class NotASpeedResultTest : public ::testing::TestWithParam<HubMessage>
{
};

TEST_P(NotASpeedResultTest, HasNoBannerAndIsNotASpeedResult)
{
    DisplayState displayState;
    EXPECT_FALSE(displayState.IsSpeedResult(GetParam()));
    EXPECT_EQ(displayState.SpeedResultBannerFor(GetParam(), true), "");
}

INSTANTIATE_TEST_SUITE_P(
    AnMcqResultAResultWithoutAnswerOrFlagAndAnotherMessage,
    NotASpeedResultTest,
    ::testing::Values(HubMessage{"question_result"}.WithCorrectAnswer("B").WithCorrect(true),
                      HubMessage{"question_result"}.WithCorrect(true),
                      HubMessage{"question_result"}.WithCorrectAnswer("Paris"),
                      HubMessage{"auth_success"}.WithCorrectAnswer("Paris").WithCorrect(true)));

// Né vert (contrat) : un résultat MCQ ne lit pas `correct` (US-FW-013 CA-2) et n'a pas de bandeau d'état.
TEST(DisplayStateTest, McqQuestionResultShouldNotDependOnTheCorrectFlag)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B").WithCorrect(false);
    EXPECT_EQ(displayState.LcdTextFor(message), (ColoredText{{"Bonne réponse : ", Palette::White}, {"B", Palette::Gold}}));
}

TEST(DisplayStateTest, QuestionResultWithoutCorrectAnswerShouldLeaveTheScreenUnchanged)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.LcdTextFor(HubMessage{"question_result"}.WithCorrect(true).WithPlayerAnswer("C")), "");
}

TEST(DisplayStateTest, SpeedQuestionResultWithoutCorrectFlagShouldLeaveTheScreenUnchanged)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.LcdTextFor(HubMessage{"question_result"}.WithCorrectAnswer("Paris")), "");
}

class McqLetterTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(McqLetterTest, QuestionResultShouldTreatTheLetterAsAnMcqAnswer)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer(GetParam());
    EXPECT_EQ(displayState.LcdTextFor(message), (ColoredText{{"Bonne réponse : ", Palette::White}, {GetParam(), Palette::Gold}}));
}

INSTANTIATE_TEST_SUITE_P(
    TheFourChoiceLetters,
    McqLetterTest,
    ::testing::Values("A", "B", "C", "D"));

using HighlightCase = std::pair<std::string, size_t>;

class HighlightedZoneTest : public ::testing::TestWithParam<HighlightCase>
{
};

TEST_P(HighlightedZoneTest, McqQuestionResultShouldHighlightTheZoneOfTheCorrectAnswer)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer(GetParam().first).WithPlayerAnswer("C");
    EXPECT_EQ(displayState.HighlightedZoneFor(message), static_cast<int>(GetParam().second));
}

INSTANTIATE_TEST_SUITE_P(
    TheFourChoiceLetters,
    HighlightedZoneTest,
    ::testing::Values(HighlightCase{"A", 0}, HighlightCase{"B", 1}, HighlightCase{"C", 2}, HighlightCase{"D", 3}));

TEST(DisplayStateTest, SpeedQuestionResultShouldHighlightNoZone)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(true);
    EXPECT_EQ(displayState.HighlightedZoneFor(message), DisplayState::NoZone);
}

TEST(DisplayStateTest, QuestionResultWithoutCorrectAnswerShouldHighlightNoZone)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.HighlightedZoneFor(HubMessage{"question_result"}.WithPlayerAnswer("C")), DisplayState::NoZone);
}

TEST(DisplayStateTest, AMessageOtherThanQuestionResultShouldHighlightNoZone)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.HighlightedZoneFor(HubMessage{"auth_success"}.WithCorrectAnswer("B")), DisplayState::NoZone);
}

// US-FW-013 CA-4 : la zone du joueur est celle de son `player_answer` quand c'est une lettre de A à D, juste ou fausse.
struct PlayerZoneCase
{
    std::string correct;
    std::string player;
    int zone;
};

class PlayerZoneTest : public ::testing::TestWithParam<PlayerZoneCase>
{
};

TEST_P(PlayerZoneTest, AWrongChoiceLetterShouldMapToItsZone)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer(GetParam().correct).WithPlayerAnswer(GetParam().player);
    EXPECT_EQ(displayState.PlayerZoneFor(message), GetParam().zone);
}

INSTANTIATE_TEST_SUITE_P(
    TheFourChoiceLetters,
    PlayerZoneTest,
    ::testing::Values(PlayerZoneCase{"B", "A", 0}, PlayerZoneCase{"A", "B", 1}, PlayerZoneCase{"A", "C", 2}, PlayerZoneCase{"A", "D", 3}));

// Un joueur qui a la bonne réponse a sa zone marquée, comme celui qui s'est trompé : la carte or porte son cadre et son étiquette (CA-4 réécrit, qcm-07).
class RightPlayerAnswerTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(RightPlayerAnswerTest, ShouldMarkTheZoneOfTheCorrectAnswer)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer(GetParam()).WithPlayerAnswer(GetParam());
    EXPECT_EQ(displayState.PlayerZoneFor(message), DisplayState::ZoneIndexForAnswer(GetParam()[0]));
}

INSTANTIATE_TEST_SUITE_P(
    TheFourChoiceLetters,
    RightPlayerAnswerTest,
    ::testing::Values("A", "B", "C", "D"));

// Une réponse de plusieurs caractères n'est pas une lettre de A à D, même si elle en commence par une (CA-1, CA-4).
TEST(DisplayStateTest, APlayerAnswerOfSeveralCharactersShouldMarkNoPlayerZone)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B").WithPlayerAnswer("AB");
    EXPECT_EQ(displayState.PlayerZoneFor(message), DisplayState::NoZone);
}

// Un `question_result` SPEED n'a pas de `player_answer` au sens du marquage : seul un résultat MCQ (CA-1) a une zone du joueur.
TEST(DisplayStateTest, ASpeedResultShouldMarkNoPlayerZone)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(false).WithPlayerAnswer("A");
    EXPECT_EQ(displayState.PlayerZoneFor(message), DisplayState::NoZone);
}

// Né vert (contrat, US-FW-013 CA-4) : aucune zone marquée si `player_answer` est absent (ou `null`, ou non textuel : le message n'en porte alors aucun) ou hors de A à D (minuscule, autre lettre, vide).
TEST(DisplayStateTest, AResultWithoutPlayerAnswerShouldMarkNoPlayerZone)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B");
    EXPECT_EQ(displayState.PlayerZoneFor(message), DisplayState::NoZone);
}

class OutOfRangePlayerAnswerTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(OutOfRangePlayerAnswerTest, ShouldMarkNoPlayerZone)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B").WithPlayerAnswer(GetParam());
    EXPECT_EQ(displayState.PlayerZoneFor(message), DisplayState::NoZone);
}

INSTANTIATE_TEST_SUITE_P(
    NotALetterFromAToD,
    OutOfRangePlayerAnswerTest,
    ::testing::Values("E", "c", "", " ", "1"));

using ChosenLetterCase = std::pair<char, int>;

class ChosenZoneTest : public ::testing::TestWithParam<ChosenLetterCase>
{
};

TEST_P(ChosenZoneTest, AChosenLetterShouldMapToItsZone)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.ZoneIndexForAnswer(GetParam().first), GetParam().second);
}

INSTANTIATE_TEST_SUITE_P(
    TheFourChoiceLetters,
    ChosenZoneTest,
    ::testing::Values(ChosenLetterCase{'A', 0}, ChosenLetterCase{'B', 1}, ChosenLetterCase{'C', 2}, ChosenLetterCase{'D', 3}));

TEST(DisplayStateTest, ACharacterOutsideTheFourLettersShouldChooseNoZone)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.ZoneIndexForAnswer('E'), DisplayState::NoZone);
    EXPECT_EQ(displayState.ZoneIndexForAnswer('@'), DisplayState::NoZone);
    EXPECT_EQ(displayState.ZoneIndexForAnswer('a'), DisplayState::NoZone);
}

using FixedTextCase = std::pair<std::string, std::string>;

class MessageWithFixedTextTest : public ::testing::TestWithParam<FixedTextCase>
{
};

TEST_P(MessageWithFixedTextTest, ShouldDisplayItsFixedTextOnScreen)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.LcdTextFor(HubMessage{GetParam().first}), GetParam().second);
}

INSTANTIATE_TEST_SUITE_P(
    MessagesWithAFixedText,
    MessageWithFixedTextTest,
    ::testing::Values(
        FixedTextCase{"answer_received", "Réponse enregistrée"}));

// US-FW-012 CA-10, décision #129 S3 : « Raté… » en rose, puis « Éliminé pour cette question » en lavande, sur deux lignes.
TEST(DisplayStateTest, TheEliminationOfAnInvalidatedBuzzIsTwoLinesOfTwoColors)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.LcdTextFor(HubMessage{"buzz_invalidated"}),
              (ColoredText{{"Raté…\n", Palette::Pink}, {"Éliminé pour cette question", Palette::Lavender}}));
}

class MessageWithoutDisplayTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(MessageWithoutDisplayTest, ShouldHaveNoTextToDisplay)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.LcdTextFor(HubMessage{GetParam()}), "");
}

INSTANTIATE_TEST_SUITE_P(
    MessagesLeavingTheScreenUnchanged,
    MessageWithoutDisplayTest,
    ::testing::Values("timer_tick", "buzz_accepted", "buzz_locked", "play_sound_url", "play_system_sound", "token_expiring_soon", "unknown_type"));

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
TEST(DisplayStateTest, AnswerReceivedShouldKeepTheZonesOnScreen)
{
    DisplayState displayState;
    EXPECT_TRUE(displayState.KeepsZonesFor(HubMessage{"answer_received"}));
}

class MessageThatReplacesTheZonesTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(MessageThatReplacesTheZonesTest, ShouldNotKeepTheZonesOnScreen)
{
    DisplayState displayState;
    EXPECT_FALSE(displayState.KeepsZonesFor(HubMessage{GetParam()}));
}

INSTANTIATE_TEST_SUITE_P(
    MessagesOtherThanAnswerReceived,
    MessageThatReplacesTheZonesTest,
    ::testing::Values("auth_success", "buzz_accepted", "question_choices", "question_result", "timer_end"));
