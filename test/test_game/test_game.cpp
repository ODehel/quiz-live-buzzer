#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "BuzzerBehavior.h"
#include "../mocks/GameMocks.h"

class BuzzerBehaviorTest : public ::testing::Test
{
protected:
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
};

TEST_F(BuzzerBehaviorTest, InertBuzzerDoesNotSendAnswerOnButtonPress)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);

    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, ArmedBuzzerSendsAnswerOnceOnDoubleButtonPress)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(1);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, SpeedArmedBuzzerSendsBuzzOnceOnDoubleBuzzPress)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, SpeedArmedBuzzerIgnoresMcqPress)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, McqArmedBuzzerIgnoresBuzzPress)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, McqArmedBuzzerStaysMcqArmedOnBuzzPress)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('A')).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(1);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnBuzzPressed();

    EXPECT_TRUE(reader.IsArmed());
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, TimerEndDisarmsMcqArmedBuzzer)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnTimerEnd();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, SpeedArmedBuzzerSendsBuzzOnBuzzPress)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, BuzzUnlockedSendsBuzzOnBuzzPress)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnBuzzUnlocked();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, TimerEndDisarmsBuzzArmedBuzzer)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnTimerEnd();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, EliminatedBuzzerIgnoresButtonPress)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnEliminated();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, EliminatedBuzzerIgnoresBuzzPress)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnEliminated();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, EliminatedBuzzerIsNoLongerArmed)
{
    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnEliminated();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(BuzzerBehaviorTest, EliminatedBuzzerIsNotArmedByQuestionChoices)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);

    buzzerBehavior.OnEliminated();
    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(BuzzerBehaviorTest, EliminatedBuzzerIsNotArmedByQuestionOpen)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    buzzerBehavior.OnEliminated();
    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(BuzzerBehaviorTest, EliminatedBuzzerIsNotArmedByBuzzUnlocked)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    buzzerBehavior.OnEliminated();
    buzzerBehavior.OnBuzzUnlocked();
    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(BuzzerBehaviorTest, ArmedBuzzerAcknowledgesAnswerOnButtonPress)
{
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('C')).Times(1);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('C');
}

TEST_F(BuzzerBehaviorTest, ArmedBuzzerAcknowledgesBuzzOnBuzzPress)
{
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(1);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(testing::_)).Times(0);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, ArmedBuzzerAcknowledgesBeforeSendingAnswer)
{
    testing::InSequence seq;

    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('A'));
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A'));

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, ArmedBuzzerAcknowledgesBeforeSendingBuzz)
{
    testing::InSequence seq;

    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz());
    EXPECT_CALL(mockHubMessageSender, SendBuzz());

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, InertBuzzerIsNotArmed)
{
    const ArmedModeReader &reader = buzzerBehavior;

    EXPECT_FALSE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, QuestionChoicesArmTheBuzzer)
{
    const ArmedModeReader &reader = buzzerBehavior;

    buzzerBehavior.OnQuestionChoices();

    EXPECT_TRUE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, QuestionOpenArmsTheBuzzer)
{
    const ArmedModeReader &reader = buzzerBehavior;

    buzzerBehavior.OnQuestionOpen();

    EXPECT_TRUE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, BuzzUnlockedArmsTheBuzzer)
{
    const ArmedModeReader &reader = buzzerBehavior;

    buzzerBehavior.OnBuzzUnlocked();

    EXPECT_TRUE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, AnswerPressDisarmsTheBuzzer)
{
    const ArmedModeReader &reader = buzzerBehavior;
    buzzerBehavior.OnQuestionChoices();

    buzzerBehavior.OnMcqPressed('A');

    EXPECT_FALSE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, BuzzPressDisarmsTheBuzzer)
{
    const ArmedModeReader &reader = buzzerBehavior;
    buzzerBehavior.OnQuestionOpen();

    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, TimerEndDisarmsTheBuzzer)
{
    const ArmedModeReader &reader = buzzerBehavior;
    buzzerBehavior.OnQuestionOpen();

    buzzerBehavior.OnTimerEnd();

    EXPECT_FALSE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, SpeedArmedBuzzerIgnoresQuestionChoices)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, SpeedArmedBuzzerStaysSpeedArmedOnQuestionChoices)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, QuestionOpenArmsASpeedBuzzerThatWasAlreadyArmedInMcq)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, QuestionOpenArmsASpeedBuzzerThatWasAlreadyArmedInSpeed)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(BuzzerBehaviorTest, McqArmedBuzzerIgnoresBuzzUnlocked)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnBuzzUnlocked();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, McqArmedBuzzerStaysMcqArmedOnBuzzUnlocked)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(1);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnBuzzUnlocked();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, QuestionChoicesArmsAgainAfterAnAnswer)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendAnswer('B')).Times(1);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('B');
}

TEST_F(BuzzerBehaviorTest, BuzzUnlockedArmsAgainAfterABuzz)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(2);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnBuzzUnlocked();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, QuestionOpenArmsAgainAfterABuzz)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(2);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, QuestionChoicesArmsAgainAfterTimerEnd)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer('D')).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnTimerEnd();
    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('D');
}

TEST_F(BuzzerBehaviorTest, QuestionOpenArmsAgainAfterTimerEnd)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnTimerEnd();
    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, AnswerLockIsSetBeforeTheLocalFeedback)
{
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('A'))
        .WillOnce([this](char)
                  { buzzerBehavior.OnMcqPressed('B'); });
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendAnswer('B')).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, ArmedBuzzerAcknowledgesBeforeSendingAnswerB)
{
    testing::InSequence seq;

    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('B'));
    EXPECT_CALL(mockHubMessageSender, SendAnswer('B'));

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('B');
}

TEST_F(BuzzerBehaviorTest, ArmedBuzzerAcknowledgesBeforeSendingAnswerD)
{
    testing::InSequence seq;

    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('D'));
    EXPECT_CALL(mockHubMessageSender, SendAnswer('D'));

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('D');
}

TEST_F(BuzzerBehaviorTest, SecondPressOnAnotherLetterIsNeitherSentNorAcknowledged)
{
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('A')).Times(1);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('B')).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendAnswer('B')).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnMcqPressed('B');
}

TEST_F(BuzzerBehaviorTest, TimerEndWhileInertChangesNothing)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    buzzerBehavior.OnTimerEnd();

    EXPECT_FALSE(reader.IsArmed());
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, FreshInertBuzzerIgnoresEveryPress)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    for (char letter : {'A', 'B', 'C', 'D'})
        buzzerBehavior.OnMcqPressed(letter);
    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, InertBuzzerAfterAnAnswerIgnoresEveryPress)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('A')).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');
    for (char letter : {'B', 'C', 'D'})
        buzzerBehavior.OnMcqPressed(letter);
    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, InertBuzzerAfterABuzzIgnoresEveryPress)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnBuzzPressed();
    for (char letter : {'A', 'B', 'C', 'D'})
        buzzerBehavior.OnMcqPressed(letter);

    EXPECT_FALSE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, InertBuzzerAfterTimerEndIgnoresEveryPress)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnTimerEnd();
    for (char letter : {'A', 'B', 'C', 'D'})
        buzzerBehavior.OnMcqPressed(letter);
    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, McqArmedBuzzerIgnoresAPressWhileTheLinkIsCut)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnLinkLost();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, SpeedArmedBuzzerIgnoresAPressWhileTheLinkIsCut)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnLinkLost();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, ArmedBuzzerKeepsItsModeWhileTheLinkIsCut)
{
    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnLinkLost();
    buzzerBehavior.OnMcqPressed('A');

    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

TEST_F(BuzzerBehaviorTest, McqArmedBuzzerSendsItsAnswerOnceTheLinkIsEstablishedAgain)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer('B')).Times(1);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('B')).Times(1);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnLinkLost();
    buzzerBehavior.OnMcqPressed('B');
    buzzerBehavior.OnLinkEstablished();
    buzzerBehavior.OnMcqPressed('B');
}

TEST_F(BuzzerBehaviorTest, SpeedArmedBuzzerSendsItsBuzzOnceTheLinkIsEstablishedAgain)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnLinkLost();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnLinkEstablished();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, ALinkEstablishedWithoutAnyLossChangesNothing)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnLinkEstablished();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, ALinkLostRepeatedKeepsThePressesIgnoredUntilTheLinkIsEstablished)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnLinkLost();
    buzzerBehavior.OnLinkLost();
    buzzerBehavior.OnBuzzPressed();
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

TEST_F(BuzzerBehaviorTest, BuzzLockIsSetBeforeTheLocalFeedback)
{
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz())
        .WillOnce([this]()
                  { buzzerBehavior.OnBuzzPressed(); });
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, SecondBuzzPressIsNeitherSentNorAcknowledged)
{
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, SpeedArmedBuzzerStaysSpeedArmedOnMcqPress)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnMcqPressed('A');

    EXPECT_TRUE(reader.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, BuzzLockedDisarmsSpeedArmedBuzzer)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzLocked();
    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, BuzzUnlockedArmsAgainAfterBuzzLocked)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzLocked();
    buzzerBehavior.OnBuzzUnlocked();

    EXPECT_TRUE(reader.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, QuestionOpenArmsAgainAfterBuzzLocked)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzLocked();
    buzzerBehavior.OnQuestionOpen();

    EXPECT_TRUE(reader.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, InertBuzzerStaysInertOnBuzzLocked)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);

    buzzerBehavior.OnBuzzLocked();
    buzzerBehavior.OnBuzzPressed();
    for (char letter : {'A', 'B', 'C', 'D'})
        buzzerBehavior.OnMcqPressed(letter);

    EXPECT_FALSE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, InertBuzzerArmsOnBuzzUnlockedAfterBuzzLocked)
{
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnBuzzLocked();
    buzzerBehavior.OnBuzzUnlocked();
    buzzerBehavior.OnBuzzPressed();
}

// Drapeau « invalidé pour cette question » (US-FW-003 CA-13, US-FW-012 CA-17, décision #112) : posé par `buzz_invalidated`, ce n'est pas un mode.
TEST_F(BuzzerBehaviorTest, InvalidatedBuzzerStaysInertOnBuzzUnlocked)
{
    // Seul le premier appui (avant l'invalidation) envoie et fait un feedback ; celui d'après `buzz_unlocked` n'envoie rien.
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnBuzzInvalidated();
    buzzerBehavior.OnBuzzUnlocked();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, QuestionOpenForgetsTheInvalidationSoThatBuzzUnlockedArmsAgain)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(3);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnBuzzInvalidated();
    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnBuzzUnlocked();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, ALinkEstablishedForgetsTheInvalidationSoThatBuzzUnlockedArmsAgain)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(2);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnBuzzInvalidated();
    buzzerBehavior.OnLinkEstablished();
    buzzerBehavior.OnBuzzUnlocked();
    buzzerBehavior.OnBuzzPressed();
}

// Nés verts (contrat) : ni `buzz_locked` ni `buzz_unlocked` ne remettent le drapeau à faux.
TEST_F(BuzzerBehaviorTest, BuzzLockedDoesNotForgetTheInvalidation)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnBuzzInvalidated();
    buzzerBehavior.OnBuzzLocked();
    buzzerBehavior.OnBuzzUnlocked();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, BuzzUnlockedDoesNotForgetTheInvalidation)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnBuzzInvalidated();
    buzzerBehavior.OnBuzzUnlocked();
    buzzerBehavior.OnBuzzUnlocked();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, McqArmedBuzzerStaysMcqArmedOnBuzzLocked)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('C')).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendAnswer('C')).Times(1);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnBuzzLocked();

    EXPECT_TRUE(reader.IsArmed());
    buzzerBehavior.OnMcqPressed('C');
}

// Un envoi que la liaison n'a pas pu écrire, hors d'une coupure détectée, réarme le buzzer dans son mode d'origine (US-FW-002 CA-10, US-FW-003 CA-11, décision #91).
TEST_F(BuzzerBehaviorTest, McqArmedBuzzerIsArmedAgainWhenTheAnswerIsNotSent)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).WillOnce(::testing::Return(false));

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');

    EXPECT_TRUE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, McqArmedBuzzerAnswersAgainWhenThePlayerPressesAfterAnAnswerThatWasNotSent)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).WillOnce(::testing::Return(false));
    EXPECT_CALL(mockHubMessageSender, SendAnswer('B')).WillOnce(::testing::Return(true));
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('A')).Times(1);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('B')).Times(1);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnMcqPressed('B');
}

TEST_F(BuzzerBehaviorTest, AnAnswerThatWasNotSentRestoresTheScreenAfterTheAcknowledgementAndTheSend)
{
    testing::InSequence seq;
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer('A'));
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).WillOnce(::testing::Return(false));
    EXPECT_CALL(mockLocalFeedback, RestoreScreenBeforePress()).Times(1);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, AnAnswerThatWasSentDoesNotRestoreTheScreen)
{
    EXPECT_CALL(mockLocalFeedback, RestoreScreenBeforePress()).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, AnAnswerThatWasNotSentIsNotRetriedWithoutANewPress)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(1).WillOnce(::testing::Return(false));

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, AnAnswerThatWasNotSentRearmsTheMcqModeAndNotTheSpeedMode)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).WillOnce(::testing::Return(false));
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, TheBuzzerStaysLockedWhileTheAnswerIsBeingSent)
{
    const ArmedModeReader &reader = buzzerBehavior;
    bool wasArmedDuringTheSend = true;
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).WillOnce(::testing::Invoke(
        [&](char)
        {
            wasArmedDuringTheSend = reader.IsArmed();
            return false;
        }));

    buzzerBehavior.OnQuestionChoices();
    buzzerBehavior.OnMcqPressed('A');

    EXPECT_FALSE(wasArmedDuringTheSend);
}

TEST_F(BuzzerBehaviorTest, SpeedArmedBuzzerIsArmedAgainWhenTheBuzzIsNotSent)
{
    const ArmedModeReader &reader = buzzerBehavior;
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).WillOnce(::testing::Return(false));

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();

    EXPECT_TRUE(reader.IsArmed());
}

TEST_F(BuzzerBehaviorTest, SpeedArmedBuzzerBuzzesAgainWhenThePlayerPressesAfterABuzzThatWasNotSent)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).WillOnce(::testing::Return(false)).WillOnce(::testing::Return(true));
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(2);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, ABuzzThatWasNotSentRestoresTheScreenAfterTheAcknowledgementAndTheSend)
{
    testing::InSequence seq;
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz());
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).WillOnce(::testing::Return(false));
    EXPECT_CALL(mockLocalFeedback, RestoreScreenBeforePress()).Times(1);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, ABuzzThatWasSentDoesNotRestoreTheScreen)
{
    EXPECT_CALL(mockLocalFeedback, RestoreScreenBeforePress()).Times(0);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, ABuzzThatWasNotSentIsNotRetriedWithoutANewPress)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1).WillOnce(::testing::Return(false));

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(BuzzerBehaviorTest, ABuzzThatWasNotSentRearmsTheSpeedModeAndNotTheMcqMode)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).WillOnce(::testing::Return(false));
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(BuzzerBehaviorTest, TheBuzzerStaysLockedWhileTheBuzzIsBeingSent)
{
    const ArmedModeReader &reader = buzzerBehavior;
    bool wasArmedDuringTheSend = true;
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).WillOnce(::testing::Invoke(
        [&]()
        {
            wasArmedDuringTheSend = reader.IsArmed();
            return false;
        }));

    buzzerBehavior.OnQuestionOpen();
    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(wasArmedDuringTheSend);
}

// Une question qui s'ouvre (`question_title`) ou se ferme (`question_result`, `game_completed`), ou une partie qui démarre (`game_started`, US-FW-019 CA-4) remet le buzzer à Inerte, sans rien émettre
// ni déclencher de feedback (US-FW-002 CA-11, décision #101).
struct QuestionBoundaryCase
{
    const char *name;
    void (BuzzerBehavior::*onMessage)();
};

class QuestionBoundaryTest : public ::testing::TestWithParam<QuestionBoundaryCase>
{
protected:
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};

    void ReceiveTheMessage()
    {
        (buzzerBehavior.*GetParam().onMessage)();
    }

    void ExpectEveryPressIsIgnored()
    {
        EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
        EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
        EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);
        EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);
        buzzerBehavior.OnMcqPressed('A');
        buzzerBehavior.OnBuzzPressed();
    }
};

TEST_P(QuestionBoundaryTest, DisarmsAnArmedMcqBuzzer)
{
    buzzerBehavior.OnQuestionChoices();

    ReceiveTheMessage();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
    ExpectEveryPressIsIgnored();
}

TEST_P(QuestionBoundaryTest, DisarmsAnArmedSpeedBuzzer)
{
    buzzerBehavior.OnQuestionOpen();

    ReceiveTheMessage();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
    ExpectEveryPressIsIgnored();
}

TEST_P(QuestionBoundaryTest, KeepsAnInertBuzzerInert)
{
    ReceiveTheMessage();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
    ExpectEveryPressIsIgnored();
}

static std::string QuestionBoundaryCaseName(const ::testing::TestParamInfo<QuestionBoundaryCase> &info)
{
    return info.param.name;
}

INSTANTIATE_TEST_SUITE_P(
    EveryMessageThatOpensOrClosesAQuestion,
    QuestionBoundaryTest,
    ::testing::Values(
        QuestionBoundaryCase{"QuestionTitle", &BuzzerBehavior::OnQuestionTitle},
        QuestionBoundaryCase{"QuestionResult", &BuzzerBehavior::OnQuestionResult},
        QuestionBoundaryCase{"GameCompleted", &BuzzerBehavior::OnGameCompleted},
        QuestionBoundaryCase{"GameStarted", &BuzzerBehavior::OnGameStarted}),
    QuestionBoundaryCaseName);
