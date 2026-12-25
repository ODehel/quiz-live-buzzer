#include <gtest/gtest.h>
#include "MessageDeserializer.h"

TEST(MessageDeserializerTest, ParsedQuestionOpenMessageIsTypeQuestionOpen)
{
    MessageDeserializer deserializer;
    EXPECT_EQ(deserializer.Parse("{\"type\":\"question_open\"}")->Type(), "question_open");
}

TEST(MessageDeserializerTest, ParsedQuestionChoicesMessageIsTypeQuestionChoices)
{
    MessageDeserializer deserializer;
    EXPECT_EQ(deserializer.Parse("{\"type\":\"question_choices\"}")->Type(), "question_choices");
}

// US-FW-011 CA-7 : le chrono part de `time_limit`, un nombre entier de secondes ; un champ absent ou d'un autre type n'est pas une durée.
TEST(MessageDeserializerTest, ParsedQuestionChoicesHasItsTimeLimit)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_choices\",\"time_limit\":30}").value();

    EXPECT_TRUE(message.HasTimeLimit());
    EXPECT_EQ(message.TimeLimit(), 30);
}

class UnusableTimeLimitTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(UnusableTimeLimitTest, ParsedQuestionChoicesHasNoTimeLimit)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse(GetParam())->HasTimeLimit());
}

INSTANTIATE_TEST_SUITE_P(AbsentOrNotAnInteger, UnusableTimeLimitTest,
                         ::testing::Values(std::string{"{\"type\":\"question_choices\"}"}, std::string{"{\"type\":\"question_choices\",\"time_limit\":\"30\"}"},
                                           std::string{"{\"type\":\"question_choices\",\"time_limit\":2.5}"}, std::string{"{\"type\":\"question_choices\",\"time_limit\":null}"}));

TEST(MessageDeserializerTest, ParsedTimerTickHasItsRemainingSeconds)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"timer_tick\",\"remaining_seconds\":25}").value();

    EXPECT_TRUE(message.HasRemainingSeconds());
    EXPECT_EQ(message.RemainingSeconds(), 25);
}

TEST(MessageDeserializerTest, ParsedTimerTickWithoutRemainingSecondsHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"timer_tick\"}")->HasRemainingSeconds());
}

TEST(MessageDeserializerTest, ParsedTimerTickWithATextRemainingSecondsHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"timer_tick\",\"remaining_seconds\":\"25\"}")->HasRemainingSeconds());
}

// US-FW-012 CA-3, décision #246 : le chrono de la rapidité part de `time_limit` ou de `remaining_seconds` d'un `question_open`, repart de celui d'un `buzz_unlocked` et se fige sur celui d'un `buzz_locked`
// (le hub l'envoie depuis sa PR #442, copie du protocole : `docs/protocol/messages.json`).
TEST(MessageDeserializerTest, ParsedQuestionOpenHasItsTimeLimitAndItsRemainingSeconds)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_open\",\"time_limit\":30,\"remaining_seconds\":12}").value();

    EXPECT_EQ(message.TimeLimit(), 30);
    EXPECT_EQ(message.RemainingSeconds(), 12);
}

TEST(MessageDeserializerTest, ParsedBuzzUnlockedHasItsRemainingSeconds)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"buzz_unlocked\",\"remaining_seconds\":12}").value();

    EXPECT_TRUE(message.HasRemainingSeconds());
    EXPECT_EQ(message.RemainingSeconds(), 12);
}

TEST(MessageDeserializerTest, ParsedBuzzLockedHasItsRemainingSeconds)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"buzz_locked\",\"buzzer_username\":\"Alice\",\"remaining_seconds\":14}").value();

    EXPECT_TRUE(message.HasRemainingSeconds());
    EXPECT_EQ(message.RemainingSeconds(), 14);
}

TEST(MessageDeserializerTest, ParsedBuzzLockedWithoutRemainingSecondsHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"buzz_locked\",\"buzzer_username\":\"Alice\"}")->HasRemainingSeconds());
}

TEST(MessageDeserializerTest, ParsedBuzzLockedHasItsBuzzerUsername)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"buzz_locked\",\"buzzer_username\":\"Alice\"}").value();

    EXPECT_TRUE(message.HasBuzzerUsername());
    EXPECT_EQ(message.BuzzerUsername(), "Alice");
}

TEST(MessageDeserializerTest, ParsedBuzzLockedWithoutBuzzerUsernameHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"buzz_locked\"}")->HasBuzzerUsername());
}

TEST(MessageDeserializerTest, ParsedBuzzLockedWithANumericBuzzerUsernameHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"buzz_locked\",\"buzzer_username\":42}")->HasBuzzerUsername());
}

TEST(MessageDeserializerTest, ParsedBuzzLockedHasItsParticipantName)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"buzz_locked\",\"buzzer_username\":\"quiz_buzzer_02\",\"participant_name\":\"Julien\"}").value();

    EXPECT_TRUE(message.HasParticipantName());
    EXPECT_EQ(message.ParticipantName(), "Julien");
    EXPECT_EQ(message.BuzzerUsername(), "quiz_buzzer_02");
}

TEST(MessageDeserializerTest, ParsedBuzzLockedWithoutParticipantNameHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"buzz_locked\",\"buzzer_username\":\"quiz_buzzer_02\"}")->HasParticipantName());
}

TEST(MessageDeserializerTest, ParsedBuzzLockedWithANumericParticipantNameHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"buzz_locked\",\"participant_name\":42}")->HasParticipantName());
}

TEST(MessageDeserializerTest, ParsedAuthSuccessHasItsUsername)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"auth_success\",\"role\":\"buzzer\",\"username\":\"quiz_buzzer_01\",\"expires_in\":3600}").value();

    EXPECT_EQ(message.Username(), "quiz_buzzer_01");
}

TEST(MessageDeserializerTest, ParsedAuthSuccessWithoutUsernameHasAnEmptyOne)
{
    MessageDeserializer deserializer;

    EXPECT_EQ(deserializer.Parse("{\"type\":\"auth_success\"}")->Username(), "");
}

TEST(MessageDeserializerTest, ParsedAuthSuccessWithANumericUsernameHasAnEmptyOne)
{
    MessageDeserializer deserializer;

    EXPECT_EQ(deserializer.Parse("{\"type\":\"auth_success\",\"username\":42}")->Username(), "");
}

TEST(MessageDeserializerTest, ParsedQuestionOpenHasItsTitle)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_open\",\"title\":\"Quelle est la capitale du Portugal ?\"}").value();

    EXPECT_EQ(message.Title(), "Quelle est la capitale du Portugal ?");
}

TEST(MessageDeserializerTest, ParsedQuestionOpenWithoutTitleHasAnEmptyTitle)
{
    MessageDeserializer deserializer;

    EXPECT_EQ(deserializer.Parse("{\"type\":\"question_open\"}")->Title(), "");
}

TEST(MessageDeserializerTest, ParsedQuestionOpenWithANumericTitleHasAnEmptyTitle)
{
    MessageDeserializer deserializer;

    EXPECT_EQ(deserializer.Parse("{\"type\":\"question_open\",\"title\":42}")->Title(), "");
}

// Nés verts (US-FW-012 CA-1, CA-2) : le numéro de l'en-tête de l'écran d'ouverture vient du `question_index` d'un `question_open`, lu comme pour les autres messages.
TEST(MessageDeserializerTest, ParsedQuestionOpenHasItsQuestionIndex)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_open\",\"question_index\":2,\"title\":\"Quel fleuve ?\"}").value();

    EXPECT_TRUE(message.HasQuestionIndex());
    EXPECT_EQ(message.QuestionIndex(), 2);
}

TEST(MessageDeserializerTest, ParsedQuestionOpenWithoutQuestionIndexHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_open\",\"title\":\"Quel fleuve ?\"}")->HasQuestionIndex());
}

TEST(MessageDeserializerTest, ParsedQuestionOpenWithANonIntegerQuestionIndexHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_open\",\"question_index\":\"2\"}")->HasQuestionIndex());
    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_open\",\"question_index\":2.5}")->HasQuestionIndex());
}

TEST(MessageDeserializerTest, ParsedQuestionTitleHasItsQuestionIndex)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_title\",\"question_index\":2,\"title\":\"Quelle est la capitale du Portugal ?\"}").value();

    EXPECT_TRUE(message.HasQuestionIndex());
    EXPECT_EQ(message.QuestionIndex(), 2);
}

TEST(MessageDeserializerTest, ParsedQuestionTitleWithTheFirstQuestionIndexHasIt)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_title\",\"question_index\":0,\"title\":\"Quelle est la capitale de la France ?\"}").value();

    EXPECT_TRUE(message.HasQuestionIndex());
    EXPECT_EQ(message.QuestionIndex(), 0);
}

TEST(MessageDeserializerTest, ParsedQuestionTitleWithoutQuestionIndexHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_title\",\"title\":\"Quelle est la capitale de la France ?\"}")->HasQuestionIndex());
}

TEST(MessageDeserializerTest, ParsedQuestionTitleWithATextQuestionIndexHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_title\",\"question_index\":\"2\"}")->HasQuestionIndex());
}

TEST(MessageDeserializerTest, ParsedQuestionChoicesHasItsQuestionIndex)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_choices\",\"question_index\":2,\"choices\":[\"a\",\"b\",\"c\",\"d\"],\"started_at\":\"2026-11-30T10:00:00.000Z\",\"time_limit\":30}").value();

    EXPECT_TRUE(message.HasQuestionIndex());
    EXPECT_EQ(message.QuestionIndex(), 2);
}

TEST(MessageDeserializerTest, ParsedQuestionChoicesWithATextQuestionIndexHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_choices\",\"question_index\":\"2\",\"choices\":[\"a\",\"b\",\"c\",\"d\"]}")->HasQuestionIndex());
}

TEST(MessageDeserializerTest, ParsedQuestionChoicesHasItsFourChoicesInOrder)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_choices\",\"choices\":[\"Paris\",\"Lyon\",\"Nice\",\"Lille\"]}").value();

    EXPECT_TRUE(message.HasChoices());
    EXPECT_EQ(message.Choices(), (std::vector<std::string>{"Paris", "Lyon", "Nice", "Lille"}));
}

TEST(MessageDeserializerTest, ParsedQuestionChoicesWithoutChoicesHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_choices\"}")->HasChoices());
}

TEST(MessageDeserializerTest, ParsedQuestionChoicesWithATextChoicesFieldHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_choices\",\"choices\":\"Paris\"}")->HasChoices());
}

TEST(MessageDeserializerTest, ParsedQuestionChoicesWithANumberAmongTheChoicesHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_choices\",\"choices\":[\"Paris\",2,\"Nice\",\"Lille\"]}")->HasChoices());
}

TEST(MessageDeserializerTest, ParsedQuestionResultHasItsCorrectAnswer)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_result\",\"correct_answer\":\"B\"}").value();

    EXPECT_TRUE(message.HasCorrectAnswer());
    EXPECT_EQ(message.CorrectAnswer(), "B");
}

TEST(MessageDeserializerTest, ParsedQuestionResultHasItsCorrectFlag)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_result\",\"correct\":true}").value();

    EXPECT_TRUE(message.HasCorrect());
    EXPECT_TRUE(message.Correct());
}

TEST(MessageDeserializerTest, ParsedQuestionResultWithAFalseCorrectFlagIsNotCorrect)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_result\",\"correct\":false}").value();

    EXPECT_TRUE(message.HasCorrect());
    EXPECT_FALSE(message.Correct());
}

TEST(MessageDeserializerTest, ParsedQuestionResultHasItsPlayerAnswer)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_result\",\"player_answer\":\"C\"}").value();

    EXPECT_TRUE(message.HasPlayerAnswer());
    EXPECT_EQ(message.PlayerAnswer(), "C");
}

TEST(MessageDeserializerTest, ParsedQuestionResultWithoutCorrectAnswerHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_result\"}")->HasCorrectAnswer());
}

TEST(MessageDeserializerTest, ParsedQuestionResultWithANumberAsCorrectAnswerHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_result\",\"correct_answer\":2}")->HasCorrectAnswer());
}

TEST(MessageDeserializerTest, ParsedQuestionResultWithoutCorrectFlagHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_result\"}")->HasCorrect());
}

TEST(MessageDeserializerTest, ParsedQuestionResultWithATextCorrectFlagHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_result\",\"correct\":\"true\"}")->HasCorrect());
}

TEST(MessageDeserializerTest, ParsedQuestionResultWithoutPlayerAnswerHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_result\"}")->HasPlayerAnswer());
}

TEST(MessageDeserializerTest, ParsedQuestionResultWithANumberAsPlayerAnswerHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_result\",\"player_answer\":3}")->HasPlayerAnswer());
}

TEST(MessageDeserializerTest, ParsedQuestionResultWithANullPlayerAnswerHasNone)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_result\",\"player_answer\":null}")->HasPlayerAnswer());
}

// US-FW-013 CA-7, CA-10 : le gain d'un résultat SPEED se lit dans `points_earned` quand c'est un entier ; absent ou non entier, le champ est ignoré et le gain vaut 0 (l'écran reste affiché).
TEST(MessageDeserializerTest, ParsedQuestionResultHasItsPointsEarned)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"question_result\",\"points_earned\":10}").value();

    EXPECT_EQ(message.PointsEarned(), 10);
}

TEST(MessageDeserializerTest, ParsedQuestionResultWithoutPointsEarnedHasNoPoints)
{
    MessageDeserializer deserializer;

    EXPECT_EQ(deserializer.Parse("{\"type\":\"question_result\",\"correct\":true}")->PointsEarned(), 0);
}

class NotAnIntegerPointsEarnedTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(NotAnIntegerPointsEarnedTest, ParsedQuestionResultHasNoPoints)
{
    MessageDeserializer deserializer;

    EXPECT_EQ(deserializer.Parse("{\"type\":\"question_result\",\"correct\":true,\"points_earned\":" + GetParam() + "}")->PointsEarned(), 0);
}

INSTANTIATE_TEST_SUITE_P(
    TextDecimalNullBooleanAndOverflow,
    NotAnIntegerPointsEarnedTest,
    ::testing::Values("\"10\"", "10.5", "null", "true", "99999999999"));

class InvalidHubTextTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(InvalidHubTextTest, ParsedTextThatIsNotACompleteJsonObjectWithATextTypeIsRejected)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse(GetParam()).has_value());
}

INSTANTIATE_TEST_SUITE_P(
    NotACompleteJsonObjectWithATextType,
    InvalidHubTextTest,
    ::testing::Values(
        std::string{""},
        std::string{"hello"},
        std::string{"[]"},
        std::string{"42"},
        std::string{"null"},
        std::string{"{}"},
        std::string{"{\"type\":42}"},
        std::string{"{\"type\":\"question_open\""},
        std::string{"{\"type\":\"question_open\"}garbage"}));

TEST(MessageDeserializerTest, ParsedObjectFollowedByOnlyWhitespaceIsAccepted)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"question_open\"} \r\n");

    ASSERT_TRUE(message.has_value());
    EXPECT_EQ(message->Type(), "question_open");
}

TEST(MessageDeserializerTest, ParsedObjectFollowedByASingleClosingBraceIsRejected)
{
    MessageDeserializer deserializer;

    EXPECT_FALSE(deserializer.Parse("{\"type\":\"question_open\"}}").has_value());
}

class KnownHubTypeTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(KnownHubTypeTest, ParsedMessageOfAKnownTypeIsReadAsReceived)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"" + GetParam() + "\"}");

    ASSERT_TRUE(message.has_value());
    EXPECT_EQ(message->Type(), GetParam());
}

INSTANTIATE_TEST_SUITE_P(
    TypesRoutedByTheBuzzer,
    KnownHubTypeTest,
    ::testing::Values(
        std::string{"question_choices"},
        std::string{"question_open"},
        std::string{"timer_end"},
        std::string{"buzz_unlocked"},
        std::string{"auth_success"},
        std::string{"token_expiring_soon"}));

class UnrecognizedHubTypeTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(UnrecognizedHubTypeTest, ParsedMessageOfAnUnrecognizedTypeIsReadAsReceivedAndNotNormalized)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"" + GetParam() + "\"}");

    ASSERT_TRUE(message.has_value());
    EXPECT_EQ(message->Type(), GetParam());
}

INSTANTIATE_TEST_SUITE_P(
    UnknownEmptyOrNotExactlyAKnownType,
    UnrecognizedHubTypeTest,
    ::testing::Values(
        std::string{"unknown_type"},
        std::string{""},
        std::string{"QUESTION_OPEN"},
        std::string{"Question_Choices"},
        std::string{"BUZZ_UNLOCKED"},
        std::string{"TIMER_END"},
        std::string{" question_open"},
        std::string{"question_open "},
        std::string{"timer_end "},
        std::string{"error"},
        std::string{"ERROR"}));

// `game_completed` (US-FW-018 CA-1) : le classement est lu en lignes, `rank`, `participant_name`, `cumulative_score` et `total_time_ms` de chacune.
TEST(MessageDeserializerRankingTest, ParsedGameCompletedHasItsRankingLine)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse(
        "{\"type\":\"game_completed\",\"ranking\":[{\"rank\":1,\"participant_name\":\"Camille\",\"cumulative_score\":195,\"total_time_ms\":42000}]}").value();

    ASSERT_TRUE(message.HasRanking());
    ASSERT_EQ(message.Ranking().size(), 1u);
    EXPECT_EQ(message.Ranking()[0].rank, 1);
    EXPECT_EQ(message.Ranking()[0].participantName, "Camille");
    EXPECT_EQ(message.Ranking()[0].cumulativeScore, 195);
    EXPECT_EQ(message.Ranking()[0].totalTimeMs, 42000);
}

// Les lignes gardent l'ordre et les rangs du hub : égalités comprises (1, 1, 3), rien n'est recalculé ni retrié ; `participant_order` n'est pas lu.
TEST(MessageDeserializerRankingTest, ParsedRankingKeepsTheOrderAndTheRanksOfTheHub)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse(
        "{\"type\":\"game_completed\",\"ranking\":["
        "{\"rank\":1,\"participant_name\":\"Camille\",\"cumulative_score\":195,\"total_time_ms\":42000,\"participant_order\":3},"
        "{\"rank\":1,\"participant_name\":\"Louis\",\"cumulative_score\":195,\"total_time_ms\":42000,\"participant_order\":1},"
        "{\"rank\":3,\"participant_name\":\"Inès\",\"cumulative_score\":0,\"total_time_ms\":0,\"participant_order\":2}]}").value();

    EXPECT_EQ(message.Ranking(), (std::vector<RankingLine>{{1, "Camille", 195, 42000}, {1, "Louis", 195, 42000}, {3, "Inès", 0, 0}}));
}

// Un classement inexploitable (US-FW-018 CA-1) n'est pas lu en entier : tableau absent, d'un autre type ou vide, ligne qui n'est pas un objet,
// `rank`, `cumulative_score` ou `total_time_ms` absent ou non entier, `participant_name` absent ou non texte. Une seule ligne mauvaise suffit.
class UnusableRankingTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(UnusableRankingTest, IsNotRead)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"game_completed\"" + GetParam() + "}");

    ASSERT_TRUE(message.has_value());
    EXPECT_FALSE(message->HasRanking());
}

INSTANTIATE_TEST_SUITE_P(
    EachWayARankingCanBeUnusable,
    UnusableRankingTest,
    ::testing::Values(
        std::string{""},
        std::string{",\"ranking\":null"},
        std::string{",\"ranking\":\"Camille\""},
        std::string{",\"ranking\":{\"rank\":1,\"participant_name\":\"Camille\",\"cumulative_score\":195,\"total_time_ms\":42000}"},
        std::string{",\"ranking\":[]"},
        std::string{",\"ranking\":[\"Camille\"]"},
        std::string{",\"ranking\":[{\"rank\":\"1\",\"participant_name\":\"Camille\",\"cumulative_score\":195,\"total_time_ms\":42000}]"},
        std::string{",\"ranking\":[{\"rank\":1.5,\"participant_name\":\"Camille\",\"cumulative_score\":195,\"total_time_ms\":42000}]"},
        std::string{",\"ranking\":[{\"participant_name\":\"Camille\",\"cumulative_score\":195,\"total_time_ms\":42000}]"},
        std::string{",\"ranking\":[{\"rank\":1,\"participant_name\":7,\"cumulative_score\":195,\"total_time_ms\":42000}]"},
        std::string{",\"ranking\":[{\"rank\":1,\"cumulative_score\":195,\"total_time_ms\":42000}]"},
        std::string{",\"ranking\":[{\"rank\":1,\"participant_name\":\"Camille\",\"cumulative_score\":\"195\",\"total_time_ms\":42000}]"},
        std::string{",\"ranking\":[{\"rank\":1,\"participant_name\":\"Camille\",\"total_time_ms\":42000}]"},
        std::string{",\"ranking\":[{\"rank\":1,\"participant_name\":\"Camille\",\"cumulative_score\":195,\"total_time_ms\":null}]"},
        std::string{",\"ranking\":[{\"rank\":1,\"participant_name\":\"Camille\",\"cumulative_score\":195}]"},
        std::string{",\"ranking\":[{\"rank\":1,\"participant_name\":\"Camille\",\"cumulative_score\":195,\"total_time_ms\":42000},{\"rank\":2,\"participant_name\":\"Louis\",\"cumulative_score\":\"0\",\"total_time_ms\":0}]"},
        std::string{",\"ranking\":[{\"rank\":\"1\",\"participant_name\":\"Camille\",\"cumulative_score\":195,\"total_time_ms\":42000},{\"rank\":2,\"participant_name\":\"Louis\",\"cumulative_score\":0,\"total_time_ms\":0}]"}));

// Une seule ligne est exploitable.
TEST(MessageDeserializerRankingTest, ARankingOfASingleLineIsRead)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse(
        "{\"type\":\"game_completed\",\"ranking\":[{\"rank\":1,\"participant_name\":\"Camille\",\"cumulative_score\":0,\"total_time_ms\":0}]}").value();

    EXPECT_EQ(message.Ranking(), (std::vector<RankingLine>{{1, "Camille", 0, 0}}));
}

// `intermediate_ranking` (US-FW-017 CA-1) : chaque ligne porte le `buzzer_username` de son participant, lu tel que le hub l'envoie, dans l'ordre reçu.
TEST(MessageDeserializerIntermediateRankingTest, EachLineHasTheBuzzerUsernameOfItsParticipant)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse(
        "{\"type\":\"intermediate_ranking\",\"ranking\":["
        "{\"rank\":1,\"participant_name\":\"Alice\",\"participant_order\":2,\"buzzer_username\":\"quiz_buzzer_02\",\"cumulative_score\":10,\"total_time_ms\":1234},"
        "{\"rank\":2,\"participant_name\":\"Bob\",\"participant_order\":1,\"buzzer_username\":\"quiz_buzzer_01\",\"cumulative_score\":5,\"total_time_ms\":900}]}").value();

    ASSERT_TRUE(message.HasRanking());
    ASSERT_EQ(message.Ranking().size(), 2u);
    EXPECT_EQ(message.Ranking()[0].buzzerUsername, std::optional<std::string>{"quiz_buzzer_02"});
    EXPECT_EQ(message.Ranking()[1].buzzerUsername, std::optional<std::string>{"quiz_buzzer_01"});
}

// Un `buzzer_username` qui n'est pas du texte (`null` d'un participant sans siège, absent, nombre, booléen, objet) est lu comme absent (US-FW-017 CA-1) : il ne rend pas la ligne ni le classement inexploitables.
class NoSeatBuzzerUsernameTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(NoSeatBuzzerUsernameTest, IsReadAsAbsentWithoutSpoilingTheRanking)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse(
        "{\"type\":\"intermediate_ranking\",\"ranking\":[{\"rank\":1,\"participant_name\":\"Alice\"" + GetParam() + ",\"cumulative_score\":10,\"total_time_ms\":1234}]}").value();

    ASSERT_TRUE(message.HasRanking());
    EXPECT_EQ(message.Ranking(), (std::vector<RankingLine>{{1, "Alice", 10, 1234, std::nullopt}}));
}

INSTANTIATE_TEST_SUITE_P(
    EachWayAParticipantHasNoSeat,
    NoSeatBuzzerUsernameTest,
    ::testing::Values(
        std::string{""},
        std::string{",\"buzzer_username\":null"},
        std::string{",\"buzzer_username\":7"},
        std::string{",\"buzzer_username\":true"},
        std::string{",\"buzzer_username\":{\"name\":\"quiz_buzzer_01\"}"},
        std::string{",\"buzzer_username\":[\"quiz_buzzer_01\"]"}));

// L'égalité de deux lignes compare aussi le `buzzer_username` (US-FW-017 CA-1).
TEST(RankingLineTest, TwoLinesDifferingOnlyByTheBuzzerUsernameAreNotEqual)
{
    const RankingLine withSeat{1, "Alice", 10, 1234, std::optional<std::string>{"quiz_buzzer_01"}};
    const RankingLine withoutSeat{1, "Alice", 10, 1234, std::nullopt};

    EXPECT_FALSE(withSeat == withoutSeat);
    EXPECT_TRUE(withSeat == (RankingLine{1, "Alice", 10, 1234, std::optional<std::string>{"quiz_buzzer_01"}}));
}

// Le même classement est exploitable ou non, que le type soit `game_completed` ou `intermediate_ranking` : les cinq cas inexploitables restent ceux de `UnusableRankingTest`.
TEST(MessageDeserializerIntermediateRankingTest, AnUnusableLineSpoilsTheWholeRanking)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse(
        "{\"type\":\"intermediate_ranking\",\"ranking\":[{\"rank\":1,\"participant_name\":\"Alice\",\"buzzer_username\":\"quiz_buzzer_01\",\"cumulative_score\":10,\"total_time_ms\":1234},"
        "{\"rank\":\"2\",\"participant_name\":\"Bob\",\"buzzer_username\":null,\"cumulative_score\":5,\"total_time_ms\":900}]}").value();

    EXPECT_FALSE(message.HasRanking());
}

// `game_started` (US-FW-019 CA-2) : `quiz_name` est lu tel que le hub l'envoie, sans être recalculé.
TEST(MessageDeserializerGameStartedTest, ParsedGameStartedHasItsQuizName)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"game_started\",\"quiz_name\":\"Culture générale saison 1\",\"question_count\":12}").value();

    ASSERT_TRUE(message.HasQuizName());
    EXPECT_EQ(message.QuizName(), "Culture générale saison 1");
}

// Un `quiz_name` inexploitable (US-FW-019 CA-2) n'est pas lu : absent, d'un autre type ou texte vide.
class UnusableQuizNameTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(UnusableQuizNameTest, IsNotRead)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"game_started\",\"question_count\":12" + GetParam() + "}");

    ASSERT_TRUE(message.has_value());
    EXPECT_FALSE(message->HasQuizName());
}

INSTANTIATE_TEST_SUITE_P(
    EachWayAQuizNameCanBeUnusable,
    UnusableQuizNameTest,
    ::testing::Values(
        std::string{""},
        std::string{",\"quiz_name\":null"},
        std::string{",\"quiz_name\":12"},
        std::string{",\"quiz_name\":[\"Quiz\"]"},
        std::string{",\"quiz_name\":\"\""}));

// `question_count` (US-FW-019 CA-2) : l'entier du hub, tel quel ; `player_count`, que le hub envoie aussi, n'est pas lu (décision #137 D6).
TEST(MessageDeserializerGameStartedTest, ParsedGameStartedHasItsQuestionCount)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"game_started\",\"quiz_name\":\"Quiz\",\"question_count\":12,\"player_count\":4}").value();

    ASSERT_TRUE(message.HasQuestionCount());
    EXPECT_EQ(message.QuestionCount(), 12);
}

// Un `question_count` inexploitable (US-FW-019 CA-2) n'est pas lu : absent, d'un autre type, non entier, ou inférieur à 1 (la borne : 0 refusé, 1 lu).
class UnusableQuestionCountTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(UnusableQuestionCountTest, IsNotRead)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"game_started\",\"quiz_name\":\"Quiz\"" + GetParam() + "}");

    ASSERT_TRUE(message.has_value());
    EXPECT_FALSE(message->HasQuestionCount());
}

INSTANTIATE_TEST_SUITE_P(
    EachWayAQuestionCountCanBeUnusable,
    UnusableQuestionCountTest,
    ::testing::Values(
        std::string{""},
        std::string{",\"question_count\":null"},
        std::string{",\"question_count\":\"12\""},
        std::string{",\"question_count\":12.5"},
        std::string{",\"question_count\":true"},
        std::string{",\"question_count\":0"},
        std::string{",\"question_count\":-3"}));

TEST(MessageDeserializerGameStartedTest, ParsedGameStartedOfASingleQuestionIsRead)
{
    MessageDeserializer deserializer;

    HubMessage message = deserializer.Parse("{\"type\":\"game_started\",\"quiz_name\":\"Quiz\",\"question_count\":1}").value();

    ASSERT_TRUE(message.HasQuestionCount());
    EXPECT_EQ(message.QuestionCount(), 1);
}

// `play_system_sound` (US-FW-021 CA-1, CA-2) : chacun des dix `sound_id` du catalogue, casse exacte, est lu tel quel.
class SystemSoundIdTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(SystemSoundIdTest, IsRead)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"play_system_sound\",\"sound_id\":\"" + GetParam() + "\"}");

    ASSERT_TRUE(message.has_value());
    ASSERT_TRUE(message->HasSoundId());
    EXPECT_EQ(message->SoundId(), GetParam());
}

INSTANTIATE_TEST_SUITE_P(
    EachSoundOfTheCatalogue,
    SystemSoundIdTest,
    ::testing::Values(
        std::string{"BUZZ_PRESSED"}, std::string{"BUZZ_LOCKED"}, std::string{"BUZZ_INVALIDATED"}, std::string{"CORRECT_ANSWER"}, std::string{"WRONG_ANSWER"},
        std::string{"TIMER_END"}, std::string{"GAME_START"}, std::string{"GAME_END"}, std::string{"WAITING"}, std::string{"SUSPENSE"}));

// Un `sound_id` inexploitable (US-FW-021 CA-2) : le message est ignoré en entier. Absent, `null`, non textuel, vide, hors catalogue, d'une autre casse ou avec une espace.
class UnusableSoundIdTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(UnusableSoundIdTest, IgnoresTheWholeMessage)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"play_system_sound\"" + GetParam() + "}");

    EXPECT_FALSE(message.has_value());
}

INSTANTIATE_TEST_SUITE_P(
    EachWayASoundIdCanBeUnusable,
    UnusableSoundIdTest,
    ::testing::Values(
        std::string{""},
        std::string{",\"sound_id\":null"},
        std::string{",\"sound_id\":12"},
        std::string{",\"sound_id\":[\"BUZZ_PRESSED\"]"},
        std::string{",\"sound_id\":\"\""},
        std::string{",\"sound_id\":\"UNKNOWN_SOUND\""},
        std::string{",\"sound_id\":\"buzz_pressed\""},
        std::string{",\"sound_id\":\"BUZZ_PRESSED \""}));

// Le `sound_id` n'est lu que pour `play_system_sound` : un autre type qui en porte un n'en garde pas.
TEST(MessageDeserializerSoundTest, ASoundIdOfAnotherTypeIsNotRead)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"timer_end\",\"sound_id\":\"TIMER_END\"}");

    ASSERT_TRUE(message.has_value());
    EXPECT_FALSE(message->HasSoundId());
}

// `question_media` (US-FW-020 CA-1) : le `media` et l'`url` sont lus, l'`url` telle quelle ; les autres champs sont ignorés.
class QuestionMediaTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(QuestionMediaTest, ReadsTheMediaAndTheUrlAsIs)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"question_media\",\"question_index\":0,\"media\":\"" + GetParam() +
                                                           "\",\"url\":\"http://192.168.1.10:3000/media/q 1.wav?v=2\",\"theme\":\"Histoire\"}");

    ASSERT_TRUE(message.has_value());
    EXPECT_EQ(message->QuestionIndex(), 0);
    EXPECT_EQ(message->Media(), GetParam());
    EXPECT_EQ(message->Url(), "http://192.168.1.10:3000/media/q 1.wav?v=2");
}

INSTANTIATE_TEST_SUITE_P(ImageAndSound, QuestionMediaTest, ::testing::Values(std::string{"image"}, std::string{"sound"}));

// Un `question_media` inexploitable (US-FW-020 CA-1) est ignoré en entier : un champ absent, d'un autre type, un `media` qui n'est ni `image` ni `sound`,
// une `url` vide, un `question_index` négatif (la borne permise, 0, est lue par `QuestionMediaTest`).
class UnusableQuestionMediaTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(UnusableQuestionMediaTest, IgnoresTheWholeMessage)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"question_media\"," + GetParam() + "}");

    EXPECT_FALSE(message.has_value());
}

INSTANTIATE_TEST_SUITE_P(
    EachWayAQuestionMediaCanBeUnusable,
    UnusableQuestionMediaTest,
    ::testing::Values(
        std::string{"\"media\":\"sound\",\"url\":\"http://hub/q.wav\""},
        std::string{"\"question_index\":null,\"media\":\"sound\",\"url\":\"http://hub/q.wav\""},
        std::string{"\"question_index\":\"2\",\"media\":\"sound\",\"url\":\"http://hub/q.wav\""},
        std::string{"\"question_index\":1.5,\"media\":\"sound\",\"url\":\"http://hub/q.wav\""},
        std::string{"\"question_index\":-1,\"media\":\"sound\",\"url\":\"http://hub/q.wav\""},
        std::string{"\"question_index\":2,\"url\":\"http://hub/q.wav\""},
        std::string{"\"question_index\":2,\"media\":7,\"url\":\"http://hub/q.wav\""},
        std::string{"\"question_index\":2,\"media\":\"video\",\"url\":\"http://hub/q.wav\""},
        std::string{"\"question_index\":2,\"media\":\"Sound\",\"url\":\"http://hub/q.wav\""},
        std::string{"\"question_index\":2,\"media\":\"\",\"url\":\"http://hub/q.wav\""},
        std::string{"\"question_index\":2,\"media\":\"sound\""},
        std::string{"\"question_index\":2,\"media\":\"sound\",\"url\":null"},
        std::string{"\"question_index\":2,\"media\":\"sound\",\"url\":7"},
        std::string{"\"question_index\":2,\"media\":\"sound\",\"url\":\"\""}));

// `play_sound_url` (US-FW-021 CA-1) : l'`url` du jingle est lue telle quelle.
TEST(MessageDeserializerJingleTest, ReadsTheUrlAsIs)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse(
        "{\"type\":\"play_sound_url\",\"sound_id\":\"0193b5e2-7c4a-7d1e-9f3a-2b8c4d6e1f70\",\"url\":\"http://192.168.1.10:3000/uploads/sounds/0193b5e2-7c4a-7d1e-9f3a-2b8c4d6e1f70.wav\"}");

    ASSERT_TRUE(message.has_value());
    EXPECT_EQ(message->Url(), "http://192.168.1.10:3000/uploads/sounds/0193b5e2-7c4a-7d1e-9f3a-2b8c4d6e1f70.wav");
}

// Le `sound_id` d'un jingle (l'UUID du jingle en base) n'est pas validé : seule l'`url` décide (US-FW-021 CA-2, constat 12).
class AnySoundIdOfAJingleTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(AnySoundIdOfAJingleTest, LeavesTheUrlRead)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"play_sound_url\"" + GetParam() + ",\"url\":\"http://hub/uploads/sounds/j.wav\"}");

    ASSERT_TRUE(message.has_value());
    EXPECT_EQ(message->Url(), "http://hub/uploads/sounds/j.wav");
}

INSTANTIATE_TEST_SUITE_P(
    AbsentNullNumberEmptyOrNotAUuid,
    AnySoundIdOfAJingleTest,
    ::testing::Values(
        std::string{""}, std::string{",\"sound_id\":null"}, std::string{",\"sound_id\":12"}, std::string{",\"sound_id\":\"\""}, std::string{",\"sound_id\":\"not-a-uuid\""}));

// Une `url` de jingle inexploitable (US-FW-021 CA-2) : le message est ignoré en entier. Absente, `null`, non textuelle ou vide.
class UnusableJingleUrlTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(UnusableJingleUrlTest, IgnoresTheWholeMessage)
{
    MessageDeserializer deserializer;

    std::optional<HubMessage> message = deserializer.Parse("{\"type\":\"play_sound_url\",\"sound_id\":\"0193b5e2-7c4a-7d1e-9f3a-2b8c4d6e1f70\"" + GetParam() + "}");

    EXPECT_FALSE(message.has_value());
}

INSTANTIATE_TEST_SUITE_P(
    EachWayAJingleUrlCanBeUnusable,
    UnusableJingleUrlTest,
    ::testing::Values(
        std::string{""},
        std::string{",\"url\":null"},
        std::string{",\"url\":7"},
        std::string{",\"url\":[\"http://hub/j.wav\"]"},
        std::string{",\"url\":\"\""}));

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}