#include <gtest/gtest.h>
#include "DisplayState.h"

TEST(DisplayStateTest, AuthSuccessShouldDisplayTheWaitForTheGameMasterOnTwoLines)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.LcdTextFor(HubMessage{"auth_success"}), "En attente du maître du jeu\nLa partie va bientôt commencer");
}

TEST(DisplayStateTest, GameResumedShouldDisplayTheWaitForAQuestionOnTwoLines)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.LcdTextFor(HubMessage{"game_resumed"}), "Partie en cours\nEn attente d’une question");
}

TEST(DisplayStateTest, QuestionChoicesShouldGiveOneZoneTextPerChoice)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_choices"}.WithChoices({"Paris", "Lyon", "Nice", "Lille"});
    EXPECT_EQ(displayState.ZoneTextsFor(message),
              (std::vector<std::string>{"A : Paris", "B : Lyon", "C : Nice", "D : Lille"}));
}

TEST(DisplayStateTest, QuestionChoicesShouldLabelEachZoneWithItsOwnLetter)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_choices"}.WithChoices({"1789", "1792", "1804", "1815"});
    EXPECT_EQ(displayState.ZoneTextsFor(message),
              (std::vector<std::string>{"A : 1789", "B : 1792", "C : 1804", "D : 1815"}));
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
    EXPECT_EQ(displayState.LcdTextForBuzzSent(), "Buzz envoyé");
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

TEST(DisplayStateTest, QuestionTitleShouldDisplayTheQuestionNumberAndTitleOnScreen)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_title"}.WithQuestionIndex(0).WithTitle("Quelle est la capitale de la France ?");
    EXPECT_EQ(displayState.LcdTextFor(message), "Question 1 : Quelle est la capitale de la France ?");
}

TEST(DisplayStateTest, QuestionTitleShouldNumberTheQuestionFromItsIndexPlusOne)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_title"}.WithQuestionIndex(4).WithTitle("Quel fleuve traverse Lisbonne ?");
    EXPECT_EQ(displayState.LcdTextFor(message), "Question 5 : Quel fleuve traverse Lisbonne ?");
}

TEST(DisplayStateTest, QuestionTitleWithoutQuestionIndexShouldHaveNoTextToDisplay)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.LcdTextFor(HubMessage{"question_title"}.WithTitle("Quel fleuve traverse Lisbonne ?")), "");
}

TEST(DisplayStateTest, QuestionTitleWithoutTitleShouldHaveNoTextToDisplay)
{
    DisplayState displayState;
    EXPECT_EQ(displayState.LcdTextFor(HubMessage{"question_title"}.WithQuestionIndex(0)), "");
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
    EXPECT_EQ(displayState.LcdTextFor(message), "Bonne réponse : B\nVotre réponse : C");
}

TEST(DisplayStateTest, McqQuestionResultWithoutPlayerAnswerShouldDisplayOnlyTheCorrectAnswer)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B");
    EXPECT_EQ(displayState.LcdTextFor(message), "Bonne réponse : B");
}

// US-FW-013 CA-2 : l'en-tête d'un résultat MCQ tient sur une seule ligne, les deux réponses séparées par « · ».
TEST(DisplayStateTest, McqResultHeaderShouldPutTheCorrectAndThePlayerAnswerOnOneLine)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B").WithPlayerAnswer("C");
    EXPECT_EQ(displayState.McqResultHeaderFor(message), "Bonne réponse : B · Votre réponse : C");
}

// US-FW-013 CA-2 : sans `player_answer` (absent, `null` ou non textuel : le message n'en porte alors aucun), « Bonne réponse : B » seul.
TEST(DisplayStateTest, McqResultHeaderWithoutPlayerAnswerShouldHoldOnlyTheCorrectAnswer)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B");
    EXPECT_EQ(displayState.McqResultHeaderFor(message), "Bonne réponse : B");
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

TEST(DisplayStateTest, SpeedQuestionResultThatIsCorrectShouldDisplayValideOnScreen)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(true);
    EXPECT_EQ(displayState.LcdTextFor(message), "Validé");
}

// US-FW-013 CA-8 et CA-9 : le verdict d'un résultat SPEED qui n'est pas correct dépend de l'état « ce buzzer a buzzé » (US-FW-012 CA-7), passé en second argument.
TEST(DisplayStateTest, SpeedQuestionResultThatIsNotCorrectShouldDisplayRateOnScreenWhenTheBuzzerBuzzed)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(false);
    EXPECT_EQ(displayState.LcdTextFor(message, true), "Raté");
}

TEST(DisplayStateTest, SpeedQuestionResultThatIsNotCorrectShouldDisplayQuestionTermineeOnScreenWhenTheBuzzerDidNotBuzz)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(false);
    EXPECT_EQ(displayState.LcdTextFor(message, false), "Question terminée");
}

// Verrou de la règle « `correct: true` fait foi » (US-FW-013 CA-7) : l'état « a buzzé » n'est pas lu.
class SpeedResultThatIsCorrectTest : public ::testing::TestWithParam<bool>
{
};

TEST_P(SpeedResultThatIsCorrectTest, ShouldDisplayValideWhateverTheBuzzerDid)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("Paris").WithCorrect(true);
    EXPECT_EQ(displayState.LcdTextFor(message, GetParam()), "Validé");
}

INSTANTIATE_TEST_SUITE_P(
    BuzzedOrNot,
    SpeedResultThatIsCorrectTest,
    ::testing::Values(true, false));

// Né vert (contrat) : le verdict dépend du contenu SPEED seulement ; un résultat MCQ ne lit ni `correct` ni l'état « a buzzé » (US-FW-013 CA-2).
TEST(DisplayStateTest, McqQuestionResultShouldNotDependOnWhetherTheBuzzerBuzzed)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("B").WithCorrect(false);
    EXPECT_EQ(displayState.LcdTextFor(message, false), "Bonne réponse : B");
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
    EXPECT_EQ(displayState.LcdTextFor(message), "Bonne réponse : " + GetParam());
}

INSTANTIATE_TEST_SUITE_P(
    TheFourChoiceLetters,
    McqLetterTest,
    ::testing::Values("A", "B", "C", "D"));

TEST(DisplayStateTest, SpeedQuestionResultWhoseAnswerStartsWithAChoiceLetterShouldStillBeASpeedResult)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer("Berlin").WithCorrect(true);
    EXPECT_EQ(displayState.LcdTextFor(message), "Validé");
}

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

// US-FW-013 CA-4 : la zone du joueur est celle de son `player_answer` quand c'est une lettre de A à D différente de la bonne réponse.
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

// Un joueur qui a la bonne réponse n'a pas de zone marquée : sa zone est seulement blanche (CA-3).
class RightPlayerAnswerTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(RightPlayerAnswerTest, ShouldMarkNoPlayerZone)
{
    DisplayState displayState;
    HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer(GetParam()).WithPlayerAnswer(GetParam());
    EXPECT_EQ(displayState.PlayerZoneFor(message), DisplayState::NoZone);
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
        FixedTextCase{"answer_received", "Réponse enregistrée"},
        FixedTextCase{"buzz_invalidated", "Raté…\nÉliminé pour cette question"}));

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
