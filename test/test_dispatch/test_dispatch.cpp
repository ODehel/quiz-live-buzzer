#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "../mocks/GameMocks.h"
#include "BuzzerBehavior.h"
#include "HubMessageDispatcher.h"
#include "../mocks/SoundMocks.h"
#include "SoundQueue.h"

TEST(HubMessageDispatcherTest, QuestionOpenArmsSpeed)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    dispatcher.Dispatch("question_open");
    buzzerBehavior.OnBuzzPressed();
}

TEST(HubMessageDispatcherTest, QuestionOpenArmsSpeedAnMcqArmedBuzzer)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    dispatcher.Dispatch("question_choices");
    dispatcher.Dispatch("question_open");
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnBuzzPressed();
}

TEST(HubMessageDispatcherTest, QuestionChoicesArmsMcq)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(1);

    dispatcher.Dispatch("question_choices");
    buzzerBehavior.OnMcqPressed('A');
}

TEST(HubMessageDispatcherTest, TimerEndDisarmsArmedBuzzer)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    
    dispatcher.Dispatch("question_open");
    dispatcher.Dispatch("timer_end");
    buzzerBehavior.OnBuzzPressed();
}

TEST(HubMessageDispatcherTest, BuzzUnlockedArmsSpeed)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    dispatcher.Dispatch("buzz_unlocked");
    buzzerBehavior.OnBuzzPressed();
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

TEST(HubMessageDispatcherTest, BuzzAcceptedKeepsSpeedArmed)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    dispatcher.Dispatch("question_open");
    dispatcher.Dispatch("buzz_accepted");

    EXPECT_TRUE(buzzerBehavior.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST(HubMessageDispatcherTest, BuzzInvalidatedKeepsSpeedArmed)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    dispatcher.Dispatch("question_open");
    dispatcher.Dispatch("buzz_invalidated");

    EXPECT_TRUE(buzzerBehavior.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST(HubMessageDispatcherTest, BuzzAcceptedKeepsInertBuzzerInert)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    dispatcher.Dispatch("buzz_accepted");

    EXPECT_FALSE(buzzerBehavior.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST(HubMessageDispatcherTest, BuzzInvalidatedKeepsInertBuzzerInert)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    dispatcher.Dispatch("buzz_invalidated");

    EXPECT_FALSE(buzzerBehavior.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST(HubMessageDispatcherTest, BuzzUnlockedAfterBuzzInvalidatedDoesNotArmTheBuzzer)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    // Seul l'appui d'avant l'invalidation envoie ; celui d'après `buzz_unlocked` n'envoie rien et ne fait aucun feedback.
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(1);

    dispatcher.Dispatch("question_open");
    buzzerBehavior.OnBuzzPressed();
    dispatcher.Dispatch("buzz_invalidated");
    dispatcher.Dispatch("buzz_unlocked");

    EXPECT_FALSE(buzzerBehavior.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST(HubMessageDispatcherTest, BuzzLockedDisarmsSpeedArmedBuzzer)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    dispatcher.Dispatch("question_open");
    dispatcher.Dispatch("buzz_locked");

    EXPECT_FALSE(buzzerBehavior.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST(HubMessageDispatcherTest, BuzzUnlockedArmsAgainAfterBuzzLocked)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    dispatcher.Dispatch("question_open");
    dispatcher.Dispatch("buzz_locked");
    dispatcher.Dispatch("buzz_unlocked");

    EXPECT_TRUE(buzzerBehavior.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST(HubMessageDispatcherTest, BuzzLockedKeepsInertBuzzerInert)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(1);

    dispatcher.Dispatch("buzz_locked");

    EXPECT_FALSE(buzzerBehavior.IsArmed());

    dispatcher.Dispatch("buzz_unlocked");
    buzzerBehavior.OnBuzzPressed();
}

TEST(HubMessageDispatcherTest, BuzzLockedKeepsMcqArmed)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(1);

    dispatcher.Dispatch("question_choices");
    dispatcher.Dispatch("buzz_locked");

    EXPECT_TRUE(buzzerBehavior.IsArmed());
    buzzerBehavior.OnMcqPressed('A');
}

struct HubTypeCase
{
    const char *name;
    std::string type;
};

class ModeUnchangedByHubTypeTest : public ::testing::TestWithParam<HubTypeCase>
{
protected:
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    void DispatchLeavesNothingSent(const std::string &type)
    {
        EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
        EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
        dispatcher.Dispatch(type);
        ::testing::Mock::VerifyAndClearExpectations(&mockHubMessageSender);
    }

    void ExpectMcqArmedStaysArmed(const std::string &type)
    {
        dispatcher.Dispatch("question_choices");

        DispatchLeavesNothingSent(type);

        EXPECT_TRUE(buzzerBehavior.IsArmed());
        EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(1);
        EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
        buzzerBehavior.OnMcqPressed('A');
    }

    void ExpectSpeedArmedStaysArmed(const std::string &type)
    {
        dispatcher.Dispatch("question_open");

        DispatchLeavesNothingSent(type);

        EXPECT_TRUE(buzzerBehavior.IsArmed());
        EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);
        EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
        buzzerBehavior.OnBuzzPressed();
    }

    void ExpectInertStaysInert(const std::string &type)
    {
        DispatchLeavesNothingSent(type);

        EXPECT_FALSE(buzzerBehavior.IsArmed());
        EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
        EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
        EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);
        EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);
        buzzerBehavior.OnMcqPressed('A');
        buzzerBehavior.OnBuzzPressed();
    }
};

class KnownTypeWithoutEffectOnTheModeTest : public ModeUnchangedByHubTypeTest
{
};

// Un message qui ouvre ou ferme une question remet le buzzer à Inerte, sans rien émettre (US-FW-002 CA-11, décision #101) ;
// reçu par un buzzer Inerte ou Éliminé, il ne l'arme jamais.
class QuestionBoundaryDisarmsTheBuzzerTest : public ModeUnchangedByHubTypeTest
{
protected:
    void ExpectNothingIsSentOrAcknowledgedOnAnyPress()
    {
        EXPECT_FALSE(buzzerBehavior.IsArmed());
        EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
        EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
        EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);
        EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);
        buzzerBehavior.OnMcqPressed('A');
        buzzerBehavior.OnBuzzPressed();
    }
};

class UnrecognizedTypeIsIgnoredTest : public ModeUnchangedByHubTypeTest
{
};

TEST_P(KnownTypeWithoutEffectOnTheModeTest, KeepsMcqArmedBuzzerArmed)
{
    ExpectMcqArmedStaysArmed(GetParam().type);
}

TEST_P(KnownTypeWithoutEffectOnTheModeTest, KeepsSpeedArmedBuzzerArmed)
{
    ExpectSpeedArmedStaysArmed(GetParam().type);
}

TEST_P(KnownTypeWithoutEffectOnTheModeTest, KeepsInertBuzzerInert)
{
    ExpectInertStaysInert(GetParam().type);
}

TEST_P(QuestionBoundaryDisarmsTheBuzzerTest, DisarmsMcqArmedBuzzer)
{
    dispatcher.Dispatch("question_choices");

    DispatchLeavesNothingSent(GetParam().type);

    ExpectNothingIsSentOrAcknowledgedOnAnyPress();
}

TEST_P(QuestionBoundaryDisarmsTheBuzzerTest, DisarmsSpeedArmedBuzzer)
{
    dispatcher.Dispatch("question_open");

    DispatchLeavesNothingSent(GetParam().type);

    ExpectNothingIsSentOrAcknowledgedOnAnyPress();
}

TEST_P(QuestionBoundaryDisarmsTheBuzzerTest, KeepsAnInertBuzzerInert)
{
    DispatchLeavesNothingSent(GetParam().type);

    ExpectNothingIsSentOrAcknowledgedOnAnyPress();
}

TEST_P(QuestionBoundaryDisarmsTheBuzzerTest, KeepsAnEliminatedBuzzerInert)
{
    dispatcher.OnEliminated();

    DispatchLeavesNothingSent(GetParam().type);

    ExpectNothingIsSentOrAcknowledgedOnAnyPress();
}

TEST_P(UnrecognizedTypeIsIgnoredTest, KeepsMcqArmedBuzzerArmed)
{
    ExpectMcqArmedStaysArmed(GetParam().type);
}

TEST_P(UnrecognizedTypeIsIgnoredTest, KeepsSpeedArmedBuzzerArmed)
{
    ExpectSpeedArmedStaysArmed(GetParam().type);
}

TEST_P(UnrecognizedTypeIsIgnoredTest, KeepsInertBuzzerInert)
{
    ExpectInertStaysInert(GetParam().type);
}

static std::string HubTypeCaseName(const ::testing::TestParamInfo<HubTypeCase> &info)
{
    return info.param.name;
}

INSTANTIATE_TEST_SUITE_P(
    EveryKnownTypeWithoutEffect,
    KnownTypeWithoutEffectOnTheModeTest,
    ::testing::Values(
        HubTypeCase{"TimerTick", "timer_tick"},
        HubTypeCase{"AnswerReceived", "answer_received"},
        HubTypeCase{"BuzzAccepted", "buzz_accepted"},
        HubTypeCase{"BuzzInvalidated", "buzz_invalidated"},
        HubTypeCase{"GameResumed", "game_resumed"},
        HubTypeCase{"IntermediateRanking", "intermediate_ranking"},
        HubTypeCase{"TokenExpired", "token_expired"},
        HubTypeCase{"PlaySoundUrl", "play_sound_url"},
        HubTypeCase{"PlaySystemSound", "play_system_sound"}),
    HubTypeCaseName);

INSTANTIATE_TEST_SUITE_P(
    EveryTypeThatOpensOrClosesAQuestion,
    QuestionBoundaryDisarmsTheBuzzerTest,
    ::testing::Values(
        HubTypeCase{"QuestionTitle", "question_title"},
        HubTypeCase{"QuestionResult", "question_result"},
        HubTypeCase{"GameCompleted", "game_completed"},
        HubTypeCase{"GameStarted", "game_started"}),
    HubTypeCaseName);

INSTANTIATE_TEST_SUITE_P(
    UnknownEmptyMiscasedAndErrorTypes,
    UnrecognizedTypeIsIgnoredTest,
    ::testing::Values(
        HubTypeCase{"UnknownType", "some_unknown_type"},
        HubTypeCase{"EmptyType", ""},
        HubTypeCase{"UpperCaseQuestionOpen", "QUESTION_OPEN"},
        HubTypeCase{"MixedCaseQuestionChoices", "Question_Choices"},
        HubTypeCase{"UpperCaseBuzzUnlocked", "BUZZ_UNLOCKED"},
        HubTypeCase{"UpperCaseTimerEnd", "TIMER_END"},
        HubTypeCase{"LeadingSpaceQuestionOpen", " question_open"},
        HubTypeCase{"TrailingSpaceTimerEnd", "timer_end "},
        HubTypeCase{"ErrorFromTheHub", "error"},
        HubTypeCase{"UpperCaseError", "ERROR"}),
    HubTypeCaseName);

TEST(HubMessageDispatcherLinkTest, LinkLostMakesTheBuzzerIgnoreItsPresses)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    dispatcher.Dispatch("question_open");
    dispatcher.OnLinkLost();
    buzzerBehavior.OnBuzzPressed();
}

TEST(HubMessageDispatcherLinkTest, LinkEstablishedMakesTheBuzzerHearItsPressesAgain)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    dispatcher.Dispatch("question_open");
    dispatcher.OnLinkLost();
    dispatcher.OnLinkEstablished();
    buzzerBehavior.OnBuzzPressed();
}

// US-FW-021 CA-1 : `play_system_sound` aiguille chacun des dix sons vers le lecteur, dans chacun des trois modes, sans changer le mode ni rien envoyer.
enum class SoundMode
{
    Inert,
    McqArmed,
    SpeedArmed
};

// Met le buzzer dans le mode du cas avant le son : le même chemin pour le son système et le jingle.
static void PutTheBuzzerInTheMode(HubMessageDispatcher &dispatcher, SoundMode mode)
{
    if (mode == SoundMode::McqArmed)
        dispatcher.Dispatch("question_choices");
    else if (mode == SoundMode::SpeedArmed)
        dispatcher.Dispatch("question_open");
}

class PlaySystemSoundTest : public ::testing::TestWithParam<std::tuple<std::string, SoundMode>>
{
protected:
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};
};

TEST_P(PlaySystemSoundTest, PlaysTheSound)
{
    const std::string soundId = std::get<0>(GetParam());
    PutTheBuzzerInTheMode(dispatcher, std::get<1>(GetParam()));

    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId(soundId));

    EXPECT_EQ(player.attempts, (std::vector<std::string>{soundId}));
}

// L'appui qui suit le son envoie ce que le mode d'avant enverrait, et rien d'autre : le mode reste armé (ou Inerte) et le son n'envoie rien.
TEST_P(PlaySystemSoundTest, KeepsTheBuzzerInItsModeAndSendsNothing)
{
    const SoundMode mode = std::get<1>(GetParam());
    PutTheBuzzerInTheMode(dispatcher, mode);
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(mode == SoundMode::McqArmed ? 1 : 0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(mode == SoundMode::SpeedArmed ? 1 : 0);
    EXPECT_CALL(mockLocalFeedback, RestoreScreenBeforePress()).Times(0);

    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId(std::get<0>(GetParam())));
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnBuzzPressed();
}

// Au moment du son, sans appui : rien n'est envoyé et l'armement est celui d'avant (un son qui appuierait lui-même enverrait et verrouillerait).
TEST_P(PlaySystemSoundTest, SendsNothingAndKeepsTheArmingAtTheSound)
{
    const SoundMode mode = std::get<1>(GetParam());
    PutTheBuzzerInTheMode(dispatcher, mode);
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId(std::get<0>(GetParam())));

    EXPECT_EQ(buzzerBehavior.IsArmed(), mode != SoundMode::Inert);
}

INSTANTIATE_TEST_SUITE_P(
    EachSoundInEachMode,
    PlaySystemSoundTest,
    ::testing::Combine(
        ::testing::Values(std::string{"BUZZ_PRESSED"}, std::string{"BUZZ_LOCKED"}, std::string{"BUZZ_INVALIDATED"}, std::string{"CORRECT_ANSWER"}, std::string{"WRONG_ANSWER"},
                          std::string{"TIMER_END"}, std::string{"GAME_START"}, std::string{"GAME_END"}, std::string{"WAITING"}, std::string{"SUSPENSE"}),
        ::testing::Values(SoundMode::Inert, SoundMode::McqArmed, SoundMode::SpeedArmed)));

// Deux messages de suite font deux sons dans la file (US-FW-021 CA-3 par le dispatcher).
TEST(HubMessageDispatcherSoundTest, TwoMessagesInARowQueueTwoSounds)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};

    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_LOCKED"));
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_LOCKED"));
    player.Finish();
    queue.Advance();

    EXPECT_EQ(player.attempts, (std::vector<std::string>{"BUZZ_LOCKED", "BUZZ_LOCKED"}));
}

// Un message de lecture sans `sound_id` (le désérialiseur n'en laisse pas passer) ne joue rien.
TEST(HubMessageDispatcherSoundTest, APlayMessageWithoutSoundIdPlaysNothing)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};

    dispatcher.Dispatch(HubMessage{"play_system_sound"});
    dispatcher.Dispatch("play_system_sound");

    EXPECT_TRUE(player.attempts.empty());
}

// Un autre type qui porterait un `sound_id` ne joue rien.
TEST(HubMessageDispatcherSoundTest, AnotherTypeWithASoundIdPlaysNothing)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};

    dispatcher.Dispatch(HubMessage{"timer_end"}.WithSoundId("TIMER_END"));

    EXPECT_TRUE(player.attempts.empty());
}

// US-FW-021 CA-8 : au moment d'un son qui ne se joue pas, rien n'est envoyé et le buzzer reste armé.
TEST(HubMessageDispatcherSoundTest, ASoundThatFailsToPlaySendsNothingAndKeepsTheArming)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    FakeSoundPlayer player;
    player.failing = {"BUZZ_LOCKED"};
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};
    dispatcher.Dispatch("question_open");
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_LOCKED"));

    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

// US-FW-021 CA-8 : après un son qui ne s'est pas joué, l'appui envoie ce que le mode d'avant enverrait ; rien n'est demandé au retour.
TEST(HubMessageDispatcherSoundTest, APressAfterASoundThatFailedToPlaySendsAsInTheModeBefore)
{
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    FakeSoundPlayer player;
    player.failing = {"BUZZ_LOCKED"};
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};
    dispatcher.Dispatch("question_open");
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_LOCKED"));
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);
    EXPECT_CALL(mockLocalFeedback, RestoreScreenBeforePress()).Times(0);

    buzzerBehavior.OnBuzzPressed();
}

// US-FW-021 CA-9 : un appui armé, MCQ puis SPEED, ne lance aucun son : seul un message du hub en joue un.
TEST(HubMessageDispatcherSoundTest, AnArmedPressPlaysNoLocalSound)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};

    dispatcher.Dispatch("question_choices");
    buzzerBehavior.OnMcqPressed('A');
    dispatcher.Dispatch("question_open");
    buzzerBehavior.OnBuzzPressed();
    queue.Advance();

    EXPECT_TRUE(player.attempts.empty());
}

// US-FW-021 CA-5 : l'élimination coupe le son en cours, vide la file et rend muet le message de lecture suivant.
TEST(HubMessageDispatcherSoundTest, EliminationCutsTheCurrentSoundEmptiesTheQueueAndSilencesTheNextMessage)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_PRESSED"));
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_LOCKED"));

    dispatcher.OnEliminated();
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("GAME_END"));
    queue.Advance();

    EXPECT_EQ(player.stops, 1);
    EXPECT_FALSE(player.IsPlaying());
    EXPECT_EQ(player.attempts, (std::vector<std::string>{"BUZZ_PRESSED"}));
}

// US-FW-021 CA-6 : la perte de liaison laisse finir le son préchargé en cours.
TEST(HubMessageDispatcherSoundTest, LinkLostLetsTheCurrentSoundFinish)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_PRESSED"));
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_LOCKED"));

    dispatcher.OnLinkLost();

    EXPECT_EQ(player.stops, 0);
    EXPECT_TRUE(player.IsPlaying());
}

// US-FW-021 CA-6 : la perte de liaison vide la file : le son qui attendait n'est pas joué au tour suivant.
TEST(HubMessageDispatcherSoundTest, LinkLostEmptiesTheQueue)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_PRESSED"));
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_LOCKED"));
    player.Finish();

    dispatcher.OnLinkLost();
    queue.Advance();

    EXPECT_EQ(player.attempts, (std::vector<std::string>{"BUZZ_PRESSED"}));
}

// US-FW-021 CA-6 : la reconnexion ne rejoue rien : le son vidé à la perte de liaison n'est pas joué au tour suivant.
TEST(HubMessageDispatcherSoundTest, TheReconnectionReplaysNothing)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_PRESSED"));
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_LOCKED"));
    dispatcher.OnLinkLost();
    player.Finish();

    dispatcher.OnLinkEstablished();
    queue.Advance();

    EXPECT_EQ(player.attempts, (std::vector<std::string>{"BUZZ_PRESSED"}));
}

// US-FW-021 CA-6 : après la reconnexion, le son reçu se joue normalement.
TEST(HubMessageDispatcherSoundTest, AfterTheReconnectionTheNextSoundPlays)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_PRESSED"));
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_LOCKED"));
    dispatcher.OnLinkLost();
    player.Finish();
    dispatcher.OnLinkEstablished();

    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("GAME_START"));

    EXPECT_EQ(player.attempts, (std::vector<std::string>{"BUZZ_PRESSED", "GAME_START"}));
}

// Sans file (le câblage dormant de `main.cpp`), le message de lecture est sans effet : ni son, ni plantage, ni mode changé.
TEST(HubMessageDispatcherSoundTest, WithoutAQueueThePlayMessageHasNoEffect)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    dispatcher.Dispatch("question_open");
    dispatcher.Dispatch(HubMessage{"play_system_sound"}.WithSoundId("BUZZ_PRESSED"));
    dispatcher.OnLinkLost();
    dispatcher.OnEliminated();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

// Le son d'une question (US-FW-021 CA-7, US-FW-020 CA-4) : un `question_media` exploitable de type `sound` part dans la file par son `url`.
class QuestionMediaDispatchTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};

    static HubMessage QuestionMedia(const std::string &media)
    {
        return HubMessage{"question_media"}.WithQuestionIndex(2).WithMedia(media).WithUrl("http://hub/media/q3.wav");
    }
};

TEST_F(QuestionMediaDispatchTest, TheSoundOfAQuestionIsPlayedFromItsUrlByAnInertBuzzer)
{
    dispatcher.Dispatch(QuestionMedia("sound"));

    EXPECT_EQ(player.urlAttempts, (std::vector<std::string>{"http://hub/media/q3.wav"}));
}

// US-FW-021 CA-7 : un `question_media` de type `image` ne joue rien.
TEST_F(QuestionMediaDispatchTest, AnImageOfAQuestionPlaysNothing)
{
    dispatcher.Dispatch(QuestionMedia("image"));

    EXPECT_TRUE(player.attempts.empty());
}

// US-FW-021 CA-7, US-FW-020 CA-4 : un buzzer armé (MCQ non répondu, SPEED non buzzé) ignore le `question_media` en entier : muet, mode inchangé.
class QuestionMediaToAnArmedBuzzerTest : public QuestionMediaDispatchTest, public ::testing::WithParamInterface<std::string>
{
};

TEST_P(QuestionMediaToAnArmedBuzzerTest, IsMuteAndKeepsTheBuzzerArmed)
{
    dispatcher.Dispatch(GetParam());

    dispatcher.Dispatch(QuestionMedia("sound"));

    EXPECT_TRUE(player.attempts.empty());
    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

INSTANTIATE_TEST_SUITE_P(McqAndSpeed, QuestionMediaToAnArmedBuzzerTest, ::testing::Values(std::string{"question_choices"}, std::string{"question_open"}));

// Sans file (le câblage dormant de `main.cpp`), le son d'une question est sans effet : ni son, ni plantage, ni mode changé.
TEST(HubMessageDispatcherSoundTest, WithoutAQueueTheSoundOfAQuestionHasNoEffect)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    dispatcher.Dispatch(HubMessage{"question_media"}.WithQuestionIndex(0).WithMedia("sound").WithUrl("http://hub/media/q1.wav"));

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

// Un jingle du hub : `play_sound_url` avec son `url`.
static HubMessage Jingle(const std::string &url)
{
    return HubMessage{"play_sound_url"}.WithUrl(url);
}

// Le jingle du hub (US-FW-021 CA-1) : `play_sound_url` met son `url` dans la file, dans chacun des trois modes, sans changer le mode ni rien envoyer.
class PlaySoundUrlTest : public ::testing::TestWithParam<SoundMode>
{
protected:
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};
};

TEST_P(PlaySoundUrlTest, PlaysTheUrl)
{
    PutTheBuzzerInTheMode(dispatcher, GetParam());

    dispatcher.Dispatch(Jingle("http://hub/uploads/sounds/j1.wav"));

    EXPECT_EQ(player.urlAttempts, (std::vector<std::string>{"http://hub/uploads/sounds/j1.wav"}));
}

// L'appui qui suit le jingle envoie ce que le mode d'avant enverrait, et rien d'autre : le mode reste armé (ou Inerte) et le jingle n'envoie rien.
TEST_P(PlaySoundUrlTest, KeepsTheBuzzerInItsModeAndSendsNothing)
{
    const SoundMode mode = GetParam();
    PutTheBuzzerInTheMode(dispatcher, mode);
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(mode == SoundMode::McqArmed ? 1 : 0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(mode == SoundMode::SpeedArmed ? 1 : 0);
    EXPECT_CALL(mockLocalFeedback, RestoreScreenBeforePress()).Times(0);

    dispatcher.Dispatch(Jingle("http://hub/uploads/sounds/j1.wav"));
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnBuzzPressed();
}

// Au moment du jingle, sans appui : rien n'est envoyé et l'armement est celui d'avant (un jingle qui appuierait lui-même enverrait et verrouillerait).
TEST_P(PlaySoundUrlTest, SendsNothingAndKeepsTheArmingAtTheJingle)
{
    const SoundMode mode = GetParam();
    PutTheBuzzerInTheMode(dispatcher, mode);
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    dispatcher.Dispatch(Jingle("http://hub/uploads/sounds/j1.wav"));

    EXPECT_EQ(buzzerBehavior.IsArmed(), mode != SoundMode::Inert);
}

INSTANTIATE_TEST_SUITE_P(InEachMode, PlaySoundUrlTest, ::testing::Values(SoundMode::Inert, SoundMode::McqArmed, SoundMode::SpeedArmed));

// Sans file (le câblage dormant de `main.cpp`), le jingle est sans effet : ni son, ni plantage, ni mode changé.
TEST(HubMessageDispatcherSoundTest, WithoutAQueueTheJingleHasNoEffect)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};

    dispatcher.Dispatch("question_open");
    dispatcher.Dispatch(Jingle("http://hub/uploads/sounds/j1.wav"));

    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

// Le jingle suit la file du son d'une question (US-FW-021 CA-3, CA-4, CA-5 ; décision #151) : nés verts, ils prouvent que le dispatcher l'y met.
class JingleQueueTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};

    static HubMessage SystemSound(const std::string &soundId)
    {
        return HubMessage{"play_system_sound"}.WithSoundId(soundId);
    }

    void FinishTheCurrentSound()
    {
        player.Finish();
        queue.Advance();
    }
};

// US-FW-021 CA-3 : un jingle qui arrive pendant un son attend sa fin, sans le couper.
TEST_F(JingleQueueTest, TakesItsTurnAfterTheSoundInProgress)
{
    dispatcher.Dispatch(SystemSound("BUZZ_LOCKED"));

    dispatcher.Dispatch(Jingle("http://hub/uploads/sounds/j1.wav"));

    EXPECT_EQ(player.attempts, (std::vector<std::string>{"BUZZ_LOCKED"}));
    EXPECT_EQ(player.stops, 0);

    FinishTheCurrentSound();

    EXPECT_EQ(player.attempts, (std::vector<std::string>{"BUZZ_LOCKED", "http://hub/uploads/sounds/j1.wav"}));
}

// US-FW-021 CA-4 : à son tour avec un son derrière lui, le jingle se joue : seule l'ambiance système est sautée.
TEST_F(JingleQueueTest, WithASoundBehindItIsNeverSkippedAsAnAmbience)
{
    dispatcher.Dispatch(SystemSound("BUZZ_LOCKED"));
    dispatcher.Dispatch(Jingle("http://hub/uploads/sounds/j1.wav"));
    dispatcher.Dispatch(SystemSound("GAME_END"));

    FinishTheCurrentSound();

    EXPECT_EQ(player.attempts, (std::vector<std::string>{"BUZZ_LOCKED", "http://hub/uploads/sounds/j1.wav"}));
}

// US-FW-021 CA-3, constat 7 : un jingle n'est pas interruptible, le son qui arrive attend sa fin.
TEST_F(JingleQueueTest, IsNotCutByASoundThatArrives)
{
    dispatcher.Dispatch(Jingle("http://hub/uploads/sounds/j1.wav"));

    dispatcher.Dispatch(SystemSound("BUZZ_LOCKED"));

    EXPECT_EQ(player.stops, 0);
    EXPECT_EQ(player.attempts, (std::vector<std::string>{"http://hub/uploads/sounds/j1.wav"}));
}

// US-FW-021 CA-4 : l'ambiance en cours est coupée aussitôt par le jingle, qui se joue à sa place.
TEST_F(JingleQueueTest, CutsAnAmbienceInProgress)
{
    dispatcher.Dispatch(SystemSound("WAITING"));

    dispatcher.Dispatch(Jingle("http://hub/uploads/sounds/j1.wav"));

    EXPECT_EQ(player.stops, 1);
    EXPECT_EQ(player.urlAttempts, (std::vector<std::string>{"http://hub/uploads/sounds/j1.wav"}));
}

// US-FW-021 CA-5 : l'élimination coupe le jingle en cours, vide la file et rend muet le jingle suivant.
TEST_F(JingleQueueTest, EliminationCutsTheJingleInProgressEmptiesTheQueueAndSilencesTheNextJingle)
{
    dispatcher.Dispatch(Jingle("http://hub/uploads/sounds/j1.wav"));
    dispatcher.Dispatch(Jingle("http://hub/uploads/sounds/j2.wav"));

    dispatcher.OnEliminated();
    dispatcher.Dispatch(Jingle("http://hub/uploads/sounds/j3.wav"));
    queue.Advance();

    EXPECT_EQ(player.stops, 1);
    EXPECT_FALSE(player.IsPlaying());
    EXPECT_EQ(player.urlAttempts, (std::vector<std::string>{"http://hub/uploads/sounds/j1.wav"}));
}
