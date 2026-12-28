#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "../mocks/GameMocks.h"
#include "../mocks/SessionMocks.h"
#include "../mocks/ConnectionMocks.h"
#include "../mocks/StartupMocks.h"
#include "../mocks/LoginFakes.h"
#include "TokenSessionMessageSender.h"
#include "MessageSerializer.h"
#include "ReconnectionPolicy.h"
#include "ConnectionEventHandler.h"
#include "ConnectionEventListener.h"
#include "SessionMessageSender.h"
#include "BuzzerBehavior.h"
#include "HubMessageDispatcher.h"
#include "BuzzerEventTranslator.h"
#include "BuzzerEventType.h"
#include "NetworkHalt.h"
#include "LoginRefusalHalt.h"
#include "MessageRenderer.h"
#include "LcdRenderer.h"
#include "RetainingScreen.h"
#include "TappableZonesScreen.h"
#include "LoginOutcomeDisplay.h"
#include "../mocks/ScreenMocks.h"
#include "../mocks/CountdownAdjusterMocks.h"
#include "../mocks/RetainedZonesEraserMocks.h"
#include "ScreenLocalFeedback.h"
#include "../mocks/ExpectedTexts.h"
#include "../mocks/SoundMocks.h"
#include "SoundQueue.h"
#include "AcceptedTokenTracker.h"

class MockMessageRenderer : public MessageRenderer
{
public:
    MOCK_METHOD(void, Apply, (const HubMessage &), (override));
};

class MockConnectionEventListener : public ConnectionEventListener
{
public:
    MOCK_METHOD(void, OnConnectionEstablished, (), (override));
    MOCK_METHOD(void, OnConnectionLost, (), (override));
    MOCK_METHOD(void, OnConnectionAttemptFailed, (), (override));
    MOCK_METHOD(void, OnMessageReceived, (const std::string &), (override));
};

class ConnectionEventHandlerTest : public ::testing::Test
{
protected:
    MockMessageRenderer mockMessageRenderer;
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockOutOfGameDisplay> mockOutOfGameDisplay;
    ::testing::NiceMock<MockLinkStateDisplay> mockLinkStateDisplay;
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, mockMessageRenderer, mockOutOfGameDisplay, mockLinkStateDisplay, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};

    void EliminateTheBuzzer()
    {
        handler.OnMessageReceived("{\"type\":\"auth_success\"}");
        handler.OnConnectionLost();
        handler.OnConnectionLost();
        handler.OnConnectionLost();
        handler.OnConnectionLost();
    }
};

// US-FW-006 CA-3 (décision #264) : aucun nombre d'essais ratés ne met le buzzer hors jeu, le client n'est jamais fermé et la partie reprend au retour du hub.
TEST_F(ConnectionEventHandlerTest, ABuzzerWhoseHubStayedAwayForLongPlaysAgainOnceItIsBack)
{
    BuzzerEventTranslator translator{handler};
    translator.TranslateBuzzerEvent({BuzzerEventType::TextReceived, "{\"type\":\"auth_success\"}"});
    EXPECT_CALL(mockConnectionCloser, Close()).Times(0);
    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, "Connection lost"});
    for (int attempt = 0; attempt < 1000; ++attempt)
        translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, "TCP connection cleanup"});

    translator.TranslateBuzzerEvent({BuzzerEventType::Connected, ""});
    translator.TranslateBuzzerEvent({BuzzerEventType::TextReceived, "{\"type\":\"auth_success\"}"});
    translator.TranslateBuzzerEvent({BuzzerEventType::TextReceived, "{\"type\":\"question_open\"}"});

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(ConnectionEventHandlerTest, BuzzerEliminatedAtTheFourthDisconnectionAfterAuthSuccess)
{
    policy.OnAuthSuccess();

    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnConnectionLost();
    EXPECT_FALSE(policy.IsEliminated());

    handler.OnConnectionLost();
    EXPECT_TRUE(policy.IsEliminated());
}

TEST_F(ConnectionEventHandlerTest, BuzzerEliminatedAtTheThirdFailedConnectionAttemptAfterTheLossOfTheEstablishedConnection)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();

    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
    EXPECT_FALSE(policy.IsEliminated());

    handler.OnConnectionAttemptFailed();
    EXPECT_TRUE(policy.IsEliminated());
}

TEST_F(ConnectionEventHandlerTest, FailedConnectionAttemptsCountEvenWithoutALossOfTheConnectionBefore)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");

    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();

    EXPECT_TRUE(policy.IsEliminated());
}

TEST_F(ConnectionEventHandlerTest, ArmedBuzzerIsDisarmedWhenTheHubStaysUnreachable)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnMessageReceived("{\"type\":\"question_choices\"}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
    EXPECT_TRUE(buzzerBehavior.IsArmed());

    handler.OnConnectionAttemptFailed();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(ConnectionEventHandlerTest, FailedConnectionAttemptsBeforeTheFirstAuthSuccessNeverEliminate)
{
    for (int attempt = 0; attempt < 10; attempt++)
        handler.OnConnectionAttemptFailed();

    EXPECT_FALSE(policy.IsEliminated());
}

TEST_F(ConnectionEventHandlerTest, AuthSuccessBetweenFailedConnectionAttemptsResetsTheCount)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();

    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();

    EXPECT_FALSE(policy.IsEliminated());
}

TEST_F(ConnectionEventHandlerTest, ConnectionAttemptFailedEventEliminatesTheBuzzerAfterThreeFailures)
{
    BuzzerEventTranslator translator{handler};
    translator.TranslateBuzzerEvent({BuzzerEventType::TextReceived, "{\"type\":\"auth_success\"}"});
    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, ""});

    translator.TranslateBuzzerEvent({BuzzerEventType::ConnectionAttemptFailed, ""});
    translator.TranslateBuzzerEvent({BuzzerEventType::ConnectionAttemptFailed, ""});
    EXPECT_FALSE(policy.IsEliminated());

    translator.TranslateBuzzerEvent({BuzzerEventType::ConnectionAttemptFailed, ""});
    EXPECT_TRUE(policy.IsEliminated());
}

TEST_F(ConnectionEventHandlerTest, OutOfGameScreenIsShownAtTheThirdFailedConnectionAttempt)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();

    EXPECT_CALL(mockOutOfGameDisplay, ShowOutOfGame()).Times(1);

    handler.OnConnectionAttemptFailed();
}

TEST_F(ConnectionEventHandlerTest, OutOfGameScreenIsNotShownBeforeTheThirdFailure)
{
    EXPECT_CALL(mockOutOfGameDisplay, ShowOutOfGame()).Times(0);

    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
}

TEST_F(ConnectionEventHandlerTest, OutOfGameScreenIsShownAtTheFourthDisconnectionAfterAuthSuccess)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnConnectionLost();

    EXPECT_CALL(mockOutOfGameDisplay, ShowOutOfGame()).Times(1);

    handler.OnConnectionLost();
}

TEST_F(ConnectionEventHandlerTest, OutOfGameScreenIsShownOnlyOnceWhateverComesAfterTheElimination)
{
    EXPECT_CALL(mockOutOfGameDisplay, ShowOutOfGame()).Times(1);

    EliminateTheBuzzer();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionLost();
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
}

TEST_F(ConnectionEventHandlerTest, FailuresBeforeTheFirstAuthSuccessNeverShowTheOutOfGameScreen)
{
    EXPECT_CALL(mockOutOfGameDisplay, ShowOutOfGame()).Times(0);

    for (int i = 0; i < 5; ++i)
    {
        handler.OnConnectionAttemptFailed();
        handler.OnConnectionLost();
    }
}

TEST_F(ConnectionEventHandlerTest, OutOfGameScreenDoesNotReplaceTheScreenOfAHaltedNetwork)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    networkHalt.Halt();

    EXPECT_CALL(mockOutOfGameDisplay, ShowOutOfGame()).Times(0);

    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
}

TEST_F(ConnectionEventHandlerTest, LinkLostIsShownAtTheLossOfTheEstablishedConnectionAsTheFirstAttempt)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");

    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(1)).Times(1);

    handler.OnConnectionLost();
}

TEST_F(ConnectionEventHandlerTest, LinkLostIsRedrawnAtEachCountedFailureWithTheNextAttempt)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    ::testing::InSequence inSequence;
    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(1)).Times(1);
    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(2)).Times(1);
    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(3)).Times(1);

    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
}

TEST_F(ConnectionEventHandlerTest, TheThirdCountedFailureShowsTheOutOfGameScreenAndNeverAFourthAttempt)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();

    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(::testing::_)).Times(0);
    EXPECT_CALL(mockOutOfGameDisplay, ShowOutOfGame()).Times(1);

    handler.OnConnectionAttemptFailed();
}

TEST_F(ConnectionEventHandlerTest, ADisconnectionCountedAsAFailureIsRedrawnWithTheNextAttempt)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();

    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(2)).Times(1);

    handler.OnConnectionLost();
}

TEST_F(ConnectionEventHandlerTest, NoLinkLostScreenBeforeTheFirstAuthSuccess)
{
    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(::testing::_)).Times(0);

    for (int i = 0; i < 5; ++i)
    {
        handler.OnConnectionLost();
        handler.OnConnectionAttemptFailed();
    }
}

TEST_F(ConnectionEventHandlerTest, NoLinkLostScreenOnceTheNetworkIsHalted)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    networkHalt.Halt();

    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(::testing::_)).Times(0);

    handler.OnConnectionAttemptFailed();
    handler.OnConnectionLost();
}

TEST_F(ConnectionEventHandlerTest, NoLinkLostScreenOnceTheBuzzerIsEliminated)
{
    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(::testing::_)).Times(3);

    EliminateTheBuzzer();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionLost();
}

TEST_F(ConnectionEventHandlerTest, SpeedArmedBuzzerIgnoresAPressWhileTheLinkIsCutAndKeepsItsMode)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    handler.OnConnectionLost();
    buzzerBehavior.OnBuzzPressed();

    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

TEST_F(ConnectionEventHandlerTest, McqArmedBuzzerIgnoresAPressWhileTheLinkIsCutAndKeepsItsMode)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);

    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnMessageReceived("{\"type\":\"question_choices\"}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    buzzerBehavior.OnMcqPressed('A');

    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

TEST_F(ConnectionEventHandlerTest, PressesStayIgnoredWhenTheConnectionOpensAgainUntilTheAuthSuccess)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    handler.OnConnectionLost();
    handler.OnConnectionEstablished();
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(ConnectionEventHandlerTest, ThePressGoesOutAgainOnceTheAuthSuccessIsReceivedAndTheModeIsTheOneOfBeforeTheLoss)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(1);

    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionEstablished();
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");

    EXPECT_TRUE(buzzerBehavior.IsArmed());
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(ConnectionEventHandlerTest, ACutLinkRestoredByTheAuthSuccessRestartsTheAttemptsAtOne)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");

    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(1)).Times(1);

    handler.OnConnectionLost();
}

TEST_F(ConnectionEventHandlerTest, AConnectionLostBeforeTheFirstAuthSuccessLeavesThePressesHeard)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(ConnectionEventHandlerTest, McqArmedBuzzerIgnoresAPressOnceEliminated)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeAnswer(::testing::_)).Times(0);

    handler.OnMessageReceived("{\"type\":\"question_choices\"}");
    EliminateTheBuzzer();
    buzzerBehavior.OnMcqPressed('A');

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(ConnectionEventHandlerTest, SpeedArmedBuzzerIgnoresAPressOnceEliminated)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockLocalFeedback, AcknowledgeBuzz()).Times(0);

    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    EliminateTheBuzzer();
    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(ConnectionEventHandlerTest, ArmedBuzzerStillAnswersAfterThreeDisconnectionsOnceTheAuthSuccessIsReceived)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer('B')).Times(1);

    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnMessageReceived("{\"type\":\"question_choices\"}");
    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    buzzerBehavior.OnMcqPressed('B');
}

TEST_F(ConnectionEventHandlerTest, QuestionChoicesReceivedOnceEliminatedArmsNothing)
{
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);

    EliminateTheBuzzer();
    handler.OnMessageReceived("{\"type\":\"question_choices\"}");
    buzzerBehavior.OnMcqPressed('A');

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(ConnectionEventHandlerTest, QuestionOpenReceivedOnceEliminatedArmsNothing)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    EliminateTheBuzzer();
    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(ConnectionEventHandlerTest, BuzzUnlockedReceivedOnceEliminatedArmsNothing)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    EliminateTheBuzzer();
    handler.OnMessageReceived("{\"type\":\"buzz_unlocked\"}");
    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(ConnectionEventHandlerTest, MessageReceivedOnceEliminatedIsNotRendered)
{
    EliminateTheBuzzer();

    EXPECT_CALL(mockMessageRenderer, Apply(::testing::_)).Times(0);

    handler.OnMessageReceived("{\"type\":\"question_choices\"}");
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
}

TEST_F(ConnectionEventHandlerTest, TokenExpiringSoonReceivedOnceEliminatedSendsNothing)
{
    EliminateTheBuzzer();

    EXPECT_CALL(mockSessionMessageSender, SendAuthRefresh()).Times(0);

    handler.OnMessageReceived("{\"type\":\"token_expiring_soon\"}");
}

TEST_F(ConnectionEventHandlerTest, SpeedBuzzArmedOnQuestionOpenMessageReceived)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(ConnectionEventHandlerTest, AuthSuccessMessageArmsThePolicy)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");

    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnConnectionLost();

    EXPECT_TRUE(policy.IsEliminated());
}

TEST_F(ConnectionEventHandlerTest, TokenExpiringSoonTriggersAuthRefresh)
{
    EXPECT_CALL(mockSessionMessageSender, SendAuthRefresh()).Times(1);

    handler.OnMessageReceived("{\"type\":\"token_expiring_soon\"}");
}

TEST_F(ConnectionEventHandlerTest, DisconnectedEventTriggersConnectionLost)
{
    BuzzerEventTranslator translator{handler};
    policy.OnAuthSuccess();

    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, ""});
    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, ""});
    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, ""});
    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, ""});

    EXPECT_TRUE(policy.IsEliminated());
}

TEST_F(ConnectionEventHandlerTest, TextReceivedEventTriggersSpeedBuzzArmed)
{
    BuzzerEventTranslator translator{handler};

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    translator.TranslateBuzzerEvent({BuzzerEventType::TextReceived, "{\"type\":\"question_open\"}"});
    buzzerBehavior.OnBuzzPressed();
}

TEST(BuzzerEventTranslatorTest, DisconnectionTriggersConnectionLost)
{
    MockConnectionEventListener mock;
    BuzzerEventTranslator translator{mock};

    EXPECT_CALL(mock, OnConnectionLost()).Times(1);

    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, ""});
}

TEST(BuzzerEventTranslatorTest, ConnectionAttemptFailedTriggersConnectionAttemptFailed)
{
    MockConnectionEventListener mock;
    BuzzerEventTranslator translator{mock};

    EXPECT_CALL(mock, OnConnectionAttemptFailed()).Times(1);
    EXPECT_CALL(mock, OnConnectionLost()).Times(0);

    translator.TranslateBuzzerEvent({BuzzerEventType::ConnectionAttemptFailed, ""});
}

// La bibliothèque WebSockets 2.7.3 n'émet rien au connect raté lui-même : au tour suivant, elle nettoie le client jamais ouvert et émet alors
// une déconnexion de raison « TCP connection cleanup ». Cette fermeture est l'échec de la tentative, pas une perte de connexion établie.
TEST(BuzzerEventTranslatorTest, DisconnectionOfAnAttemptThatNeverOpenedTriggersConnectionAttemptFailedOnly)
{
    MockConnectionEventListener mock;
    BuzzerEventTranslator translator{mock};

    EXPECT_CALL(mock, OnConnectionAttemptFailed()).Times(1);
    EXPECT_CALL(mock, OnConnectionLost()).Times(0);

    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, "TCP connection cleanup"});
}

TEST(BuzzerEventTranslatorTest, DisconnectionWithAnotherReasonStaysAConnectionLost)
{
    MockConnectionEventListener mock;
    BuzzerEventTranslator translator{mock};

    EXPECT_CALL(mock, OnConnectionLost()).Times(1);
    EXPECT_CALL(mock, OnConnectionAttemptFailed()).Times(0);

    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, "Connection lost"});
}

// Une tentative ratée ne produit qu'un événement : 2/3 après le premier échec, 3/3 après le deuxième, « Hors jeu » au troisième.
TEST_F(ConnectionEventHandlerTest, EachFailedAttemptReportedByTheLibraryCountsOnceThroughTheTranslator)
{
    BuzzerEventTranslator translator{handler};
    translator.TranslateBuzzerEvent({BuzzerEventType::TextReceived, "{\"type\":\"auth_success\"}"});

    ::testing::InSequence inSequence;
    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(1)).Times(1);
    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(2)).Times(1);
    EXPECT_CALL(mockLinkStateDisplay, ShowLinkLost(3)).Times(1);
    EXPECT_CALL(mockOutOfGameDisplay, ShowOutOfGame()).Times(1);

    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, "Connection lost"});
    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, "TCP connection cleanup"});
    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, "TCP connection cleanup"});
    translator.TranslateBuzzerEvent({BuzzerEventType::Disconnected, "TCP connection cleanup"});
}

TEST(BuzzerEventTranslatorTest, TextReceivedTriggersMessageReceived)
{
    MockConnectionEventListener mock;
    BuzzerEventTranslator translator{mock};

    EXPECT_CALL(mock, OnMessageReceived("{\"type\":\"question_open\"}")).Times(1);

    translator.TranslateBuzzerEvent({BuzzerEventType::TextReceived, "{\"type\":\"question_open\"}"});
}

TEST_F(ConnectionEventHandlerTest, EstablishedConnectionTriggersAuth)
{
    EXPECT_CALL(mockSessionMessageSender, SendAuth()).Times(1);

    handler.OnConnectionEstablished();
}

TEST(BuzzerEventTranslatorTest, ConnectionEstablishedTriggersConnectionHandling)
{
    MockConnectionEventListener mock;
    BuzzerEventTranslator translator{mock};

    EXPECT_CALL(mock, OnConnectionEstablished()).Times(1);

    translator.TranslateBuzzerEvent({BuzzerEventType::Connected, ""});
}

TEST_F(ConnectionEventHandlerTest, ReceivedMessageIsRenderedByType)
{
    EXPECT_CALL(mockMessageRenderer, Apply(::testing::Property(&HubMessage::Type, "auth_success"))).Times(1);

    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
}

TEST_F(ConnectionEventHandlerTest, BuzzerEliminatedByFailedConnectionAttemptsClosesTheConnectionToTheHub)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();

    EXPECT_CALL(mockConnectionCloser, Close()).Times(1);

    handler.OnConnectionAttemptFailed();
}

TEST_F(ConnectionEventHandlerTest, BuzzerEliminatedByDisconnectionsClosesTheConnectionToTheHub)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnConnectionLost();

    EXPECT_CALL(mockConnectionCloser, Close()).Times(1);

    handler.OnConnectionLost();
}

TEST_F(ConnectionEventHandlerTest, BuzzerNotYetEliminatedKeepsItsConnectionOpen)
{
    EXPECT_CALL(mockConnectionCloser, Close()).Times(0);

    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
}

TEST_F(ConnectionEventHandlerTest, DisconnectionEventOfTheClosedConnectionIsNotCountedOnceTheNetworkIsHalted)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
    // La bibliothèque émet la déconnexion pendant la fermeture du client.
    ON_CALL(mockConnectionCloser, Close()).WillByDefault([this]() { handler.OnConnectionLost(); });

    networkHalt.Halt();

    EXPECT_FALSE(policy.IsEliminated());
}

TEST(ConnectionEventHandlerRenderingTest, TimerEndIsRenderedWithTheModeOfBeforeTheMessage)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    MockScreen mockScreen;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, buzzerBehavior, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};
    buzzerBehavior.OnQuestionOpen();

    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{TimeUpScreen{"Question"}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"timer_end\"}");
}

TEST(ConnectionEventHandlerRenderingTest, TimerEndReceivedByAnArmedBuzzerOnceEliminatedIsNotRendered)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    ::testing::NiceMock<MockScreen> mockScreen;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, buzzerBehavior, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnConnectionLost();

    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    handler.OnMessageReceived("{\"type\":\"timer_end\"}");
}

TEST(ConnectionEventHandlerRenderingTest, QuestionChoicesReceivedByAnArmedMcqBuzzerIsNotRenderedAgain)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    MockScreen mockScreen;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, buzzerBehavior, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};

    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{ZonesScreen{std::vector<std::string>{"Paris", "Lyon", "Nice", "Lille"}, "Question"}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"Paris\",\"Lyon\",\"Nice\",\"Lille\"]}");
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"Rome\",\"Pise\",\"Turin\",\"Gênes\"]}");
}

TEST(ConnectionEventHandlerRenderingTest, QuestionChoicesReceivedByAnArmedSpeedBuzzerIsNotRenderedAndKeepsItsMode)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    MockScreen mockScreen;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, buzzerBehavior, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};
    buzzerBehavior.OnQuestionOpen();

    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{TimeUpScreen{"Question"}})).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);

    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"Paris\",\"Lyon\",\"Nice\",\"Lille\"]}");
    buzzerBehavior.OnMcqPressed('A');
    handler.OnMessageReceived("{\"type\":\"timer_end\"}");
}

// Le vrai `BuzzerBehavior`, le vrai `LcdRenderer` et le vrai `ConnectionEventHandler`, avec un écran simulé : le socle des tests de bout en bout ci-dessous.
class ConnectedBuzzerTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    MockScreen mockScreen;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, buzzerBehavior, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};
};

// « Trop tard » sous l'en-tête de la question jouée (US-FW-011 CA-9, US-FW-012 CA-12, décision #128 Q3), de bout en bout : le numéro vient de l'écran de la question, `timer_end` ne porte aucun champ.
class TimeUpHeaderRenderingTest : public ConnectedBuzzerTest
{
};

TEST_F(TimeUpHeaderRenderingTest, TimerEndOfAnArmedMcqBuzzerShowsTheNumberOfItsQuestion)
{
    handler.OnMessageReceived("{\"type\":\"question_title\",\"question_index\":2,\"title\":\"Quel fleuve traverse Lisbonne ?\"}");
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"question_index\":2,\"choices\":[\"Tage\",\"Douro\",\"Minho\",\"Seine\"]}");

    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{TimeUpScreen{"Question 3"}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"timer_end\"}");
}

TEST_F(TimeUpHeaderRenderingTest, TimerEndOfAnArmedSpeedBuzzerShowsTheNumberOfItsQuestion)
{
    handler.OnMessageReceived("{\"type\":\"question_open\",\"question_index\":4,\"title\":\"Quelle est la capitale du Portugal ?\"}");

    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{TimeUpScreen{"Question 5"}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"timer_end\"}");
}

// `buzz_unlocked` reste ignoré en entier par un buzzer déjà armé : ni écran, ni changement de mode (US-FW-002 CA-2, US-FW-012 CA-13).
class ArmingOpeningMessageRenderingTest : public ConnectedBuzzerTest
{
protected:
    const std::string buzzUnlocked{"{\"type\":\"buzz_unlocked\"}"};
};

TEST_F(ArmingOpeningMessageRenderingTest, ReceivedByAnArmedSpeedBuzzerIsNotRenderedAndKeepsItsMode)
{
    buzzerBehavior.OnQuestionOpen();

    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    handler.OnMessageReceived(buzzUnlocked);
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(ArmingOpeningMessageRenderingTest, ReceivedByAnArmedMcqBuzzerIsNotRenderedAndKeepsItsMode)
{
    buzzerBehavior.OnQuestionChoices();

    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(1);

    handler.OnMessageReceived(buzzUnlocked);
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnMcqPressed('A');
}

// `question_open` n'est plus ignoré par un buzzer armé : il le remet à zéro puis l'arme en SPEED (US-FW-003 CA-12, décision #101).
class QuestionOpenReceivedByAnArmedBuzzerTest : public ConnectedBuzzerTest
{
protected:
    void ReceiveQuestionOpen()
    {
        handler.OnMessageReceived("{\"type\":\"question_open\",\"title\":\"Quelle est la capitale du Portugal ?\"}");
    }
};

TEST_F(QuestionOpenReceivedByAnArmedBuzzerTest, ArmsASpeedBuzzerThatWasArmedInMcq)
{
    buzzerBehavior.OnQuestionChoices();

    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    ReceiveQuestionOpen();
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(QuestionOpenReceivedByAnArmedBuzzerTest, ShowsTheOpeningScreenToAnArmedMcqBuzzer)
{
    buzzerBehavior.OnQuestionChoices();

    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{SpeedOpeningScreen{"Question", "Quelle est la capitale du Portugal ?", "Appuie sur le bouton rouge"}})).Times(1);

    ReceiveQuestionOpen();
}

TEST_F(QuestionOpenReceivedByAnArmedBuzzerTest, ShowsTheOpeningScreenToAnArmedSpeedBuzzer)
{
    buzzerBehavior.OnQuestionOpen();

    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{SpeedOpeningScreen{"Question", "Quelle est la capitale du Portugal ?", "Appuie sur le bouton rouge"}})).Times(1);

    ReceiveQuestionOpen();
}

// Une question à choix multiples commence par `question_title`, qui remet le buzzer à Inerte : le `question_choices` qui suit affiche ses zones
// et arme, même si le buzzer était resté armé (`timer_end` perdu, partie abandonnée, mode conservé à la reconnexion : US-FW-002 CA-11, US-FW-011 CA-6).
class QuestionTitleThenChoicesTest : public ConnectedBuzzerTest
{
protected:
    void ExpectTheTitleThenTheZonesAndTheAnswerToBeSent()
    {
        EXPECT_CALL(mockScreen, Display(::testing::_, ScreenModel{QuestionTitleScreen{"Question 2", "Capitale ?"}})).Times(1);
        EXPECT_CALL(mockScreen, Display(::testing::_, ScreenModel{ZonesScreen{std::vector<std::string>{"Paris", "Lyon", "Nice", "Lille"}, "Question"}})).Times(1);
        EXPECT_CALL(mockHubMessageSender, SendAnswer('B')).Times(1);
    }

    void ReceiveTheTitleThenTheChoices()
    {
        handler.OnMessageReceived("{\"type\":\"question_title\",\"question_index\":1,\"title\":\"Capitale ?\"}");
        handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"Paris\",\"Lyon\",\"Nice\",\"Lille\"]}");
        buzzerBehavior.OnMcqPressed('B');
    }
};

TEST_F(QuestionTitleThenChoicesTest, ShowsTheZonesAndArmsAMcqBuzzerLeftArmedInMcq)
{
    buzzerBehavior.OnQuestionChoices();
    ExpectTheTitleThenTheZonesAndTheAnswerToBeSent();

    ReceiveTheTitleThenTheChoices();
}

TEST_F(QuestionTitleThenChoicesTest, ShowsTheZonesAndArmsAMcqBuzzerLeftArmedInSpeed)
{
    buzzerBehavior.OnQuestionOpen();
    ExpectTheTitleThenTheZonesAndTheAnswerToBeSent();

    ReceiveTheTitleThenTheChoices();
}

// Le `question_index` de `question_choices` (le hub l'émet) numérote l'en-tête des propositions, du JSON reçu à l'écran (US-FW-011 CA-3).
TEST_F(ConnectedBuzzerTest, QuestionChoicesWithItsQuestionIndexShowsTheZonesUnderAHeaderNumberedFromIt)
{
    EXPECT_CALL(mockScreen, Display(::testing::_, ScreenModel{ZonesScreen{std::vector<std::string>{"Paris", "Lyon", "Nice", "Lille"}, "Question 3", Countdown{30, 30}}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"question_choices\",\"question_index\":2,\"choices\":[\"Paris\",\"Lyon\",\"Nice\",\"Lille\"],\"started_at\":\"2026-11-30T10:00:00.000Z\",\"time_limit\":30}");
}

// Un `timer_tick` ne remplace jamais l'écran (US-FW-011 CA-8, US-FW-012 CA-4) et ne change pas le mode (US-FW-004 CA-5) : le vrai `BuzzerBehavior` le prouve par l'appui qui suit.
class TimerTickRenderingTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    MockScreen mockScreen;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, buzzerBehavior, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};
};

TEST_F(TimerTickRenderingTest, ReceivedByAnArmedMcqBuzzerKeepsTheZonesAndTheMode)
{
    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{ZonesScreen{std::vector<std::string>{"Paris", "Lyon", "Nice", "Lille"}, "Question"}})).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendAnswer('A')).Times(1);

    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"Paris\",\"Lyon\",\"Nice\",\"Lille\"]}");
    handler.OnMessageReceived("{\"type\":\"timer_tick\",\"remaining_seconds\":25}");
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnMcqPressed('A');
}

TEST_F(TimerTickRenderingTest, ReceivedByAnArmedSpeedBuzzerKeepsTheTitleAndTheMode)
{
    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{SpeedOpeningScreen{"Question", "Quelle est la capitale du Portugal ?", "Appuie sur le bouton rouge"}})).Times(1);
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    handler.OnMessageReceived("{\"type\":\"question_open\",\"title\":\"Quelle est la capitale du Portugal ?\"}");
    handler.OnMessageReceived("{\"type\":\"timer_tick\",\"remaining_seconds\":25}");
    buzzerBehavior.OnMcqPressed('A');
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(TimerTickRenderingTest, ReceivedByAnInertBuzzerIsNotRenderedAndArmsNothing)
{
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);

    handler.OnMessageReceived("{\"type\":\"timer_tick\",\"remaining_seconds\":25}");
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnMcqPressed('A');
}

class TimerTickWithoutUsableRemainingSecondsTest : public ::testing::TestWithParam<std::string>
{
protected:
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    MockScreen mockScreen;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, buzzerBehavior, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};
};

TEST_P(TimerTickWithoutUsableRemainingSecondsTest, LeavesTheScreenUnchangedForAnArmedBuzzer)
{
    buzzerBehavior.OnQuestionOpen();

    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    handler.OnMessageReceived(GetParam());
    buzzerBehavior.OnBuzzPressed();
}

INSTANTIATE_TEST_SUITE_P(
    AbsentOrNotAnInteger,
    TimerTickWithoutUsableRemainingSecondsTest,
    ::testing::Values(
        std::string{"{\"type\":\"timer_tick\"}"},
        std::string{"{\"type\":\"timer_tick\",\"remaining_seconds\":\"25\"}"},
        std::string{"{\"type\":\"timer_tick\",\"remaining_seconds\":2.5}"},
        std::string{"{\"type\":\"timer_tick\",\"remaining_seconds\":null}"}));

TEST(ConnectionEventHandlerRenderingTest, AuthSuccessIsRenderedWithTheUsernameOfTheHubInTheTopBar)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    MockScreen mockScreen;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, buzzerBehavior, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"auth_success\",\"role\":\"buzzer\",\"username\":\"quiz_buzzer_01\",\"expires_in\":3600}");
}

TEST(ConnectionEventHandlerRenderingTest, AuthSuccessThenGameResumedAreRenderedAsTwoDisplaysInOrderWithTheSameTopBar)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    MockScreen mockScreen;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, buzzerBehavior, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};

    ::testing::InSequence inSequence;
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock}})).Times(1);
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{WaitingScreen{"Partie en cours", "En attente d’une question", WaitingSymbol::Kind::Play}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"auth_success\",\"role\":\"buzzer\",\"username\":\"quiz_buzzer_01\",\"expires_in\":3600}");
    handler.OnMessageReceived("{\"type\":\"game_resumed\"}");
}

TEST(ConnectionEventHandlerRenderingTest, ThirdFailedReconnectionShowsTheOutOfGameScreenWithTheLastKnownNameThenNothingChangesIt)
{
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    ::testing::NiceMock<MockScreen> mockScreen;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, buzzerBehavior, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};
    handler.OnMessageReceived("{\"type\":\"auth_success\",\"role\":\"buzzer\",\"username\":\"quiz_buzzer_01\",\"expires_in\":3600}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01").WithLinkCut(), ScreenPresenter{}.ScreenForOutOfGame())).Times(1);
    handler.OnConnectionAttemptFailed();
    ::testing::Mock::VerifyAndClearExpectations(&mockScreen);

    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);
    handler.OnMessageReceived("{\"type\":\"auth_success\",\"role\":\"buzzer\",\"username\":\"quiz_buzzer_02\",\"expires_in\":3600}");
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"a\",\"b\",\"c\",\"d\"]}");
    handler.OnConnectionLost();
}

namespace
{
const char *const AuthSuccessOfQuizBuzzer01 = "{\"type\":\"auth_success\",\"role\":\"buzzer\",\"username\":\"quiz_buzzer_01\",\"expires_in\":3600}";

// Le câblage de `main.cpp` : le rendu et le feedback local passent par `RetainingScreen`, qui retient le dernier écran affiché.
class ConnectionLostRenderingTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    ::testing::NiceMock<MockScreen> mockScreen;
    ::testing::NiceMock<MockRegionRedrawer> mockRegionRedrawer;
    RetainingScreen retainingScreen{mockScreen, mockRegionRedrawer};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    LcdRenderer lcdRenderer{retainingScreen, buzzerBehavior, visibleTopBar, buzzedState, retainingScreen, retainingScreen};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};

    static ScreenModel Lost(int attempt, DimmedScreen dimmed, bool bannerOnly = false)
    {
        ConnectionLostScreen screen = std::get<ConnectionLostScreen>(ScreenPresenter{}.ScreenForConnectionLost(attempt));
        screen.dimmed = dimmed;
        screen.bannerOnly = bannerOnly;
        return screen;
    }
};
}

TEST_F(ConnectionLostRenderingTest, TheLossOfTheEstablishedConnectionShowsTheConnectionLostScreenOverTheLastScreenWithoutAnyHubMessage)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");

    const DimmedScreen question{"", {"un", "deux", "trois", "quatre"}, std::nullopt};
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01").WithLinkCut(), Lost(1, question))).Times(1);

    handler.OnConnectionLost();
}

TEST_F(ConnectionLostRenderingTest, EachCountedFailureRepaintsOnlyTheBannerWithTheNextAttemptAndTheThirdOneShowsTheOutOfGameScreen)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnConnectionLost();

    DimmedScreen connected;
    connected.waiting = WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock};
    const TopBar cutTopBar = TopBar::ForAccount("quiz_buzzer_01").WithLinkCut();
    ::testing::InSequence inSequence;
    EXPECT_CALL(mockScreen, Display(cutTopBar, Lost(2, connected, true))).Times(1);
    EXPECT_CALL(mockScreen, Display(cutTopBar, Lost(3, connected, true))).Times(1);
    EXPECT_CALL(mockScreen, Display(cutTopBar, ScreenModel{ScreenPresenter{}.ScreenForOutOfGame()})).Times(1);

    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
}

// Né vert (contrat, US-FW-015 CA-2, décision #115), câblage réel : la coupure après « X a buzzé » atténue le titre de la question seul, dans sa zone (ni le nom ni « a buzzé »).
TEST_F(ConnectionLostRenderingTest, TheLossAfterWhoBuzzedDimsTheTitleOfTheQuestionAlone)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"question_open\",\"question_index\":2,\"title\":\"Quel est le plus long fleuve de France ?\"}");
    handler.OnMessageReceived("{\"type\":\"buzz_locked\",\"participant_name\":\"Julien\"}");

    DimmedScreen title;
    title.title = "Quel est le plus long fleuve de France ?";
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01").WithLinkCut(), Lost(1, title))).Times(1);

    handler.OnConnectionLost();
}

// Né vert (contrat, US-FW-015 CA-2, décision #118), câblage réel : l'élimination est un texte plein écran ; sous la coupure il reste atténué tel quel, sur ses deux lignes (rien à retirer :
// il n'a ni en-tête, ni titre, ni bouton). Le choix d'« atténuer le contenu seul » (#118) n'écarte rien ici.
TEST_F(ConnectionLostRenderingTest, TheLossAfterTheEliminationDimsItsTwoLinesOfText)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"buzz_invalidated\"}");

    const DimmedScreen elimination{"Raté…\nÉliminé pour cette question", {}, std::nullopt};
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01").WithLinkCut(), Lost(1, elimination))).Times(1);

    handler.OnConnectionLost();
}

TEST_F(ConnectionLostRenderingTest, TheLocalFeedbackOfAPressIsTheLastScreenTheConnectionLostScreenDims)
{
    BuzzedState buzzedState;
    ScreenLocalFeedback localFeedback{retainingScreen, visibleTopBar, retainingScreen, buzzedState};
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");
    localFeedback.AcknowledgeAnswer('C');

    const DimmedScreen chosen{"", {"un", "deux", "trois", "quatre"}, 2};
    EXPECT_CALL(mockScreen, Display(::testing::_, Lost(1, chosen))).Times(1);

    handler.OnConnectionLost();
}

// Les deux producteurs d'écran du câblage de `main.cpp` partagent le même bandeau visible (US-FW-009 CA-3) : le nom de l'`auth_success`
// est celui du feedback local d'un appui, qui ne passe pas par `LcdRenderer`.
class SharedTopBarRenderingTest : public ConnectionLostRenderingTest
{
protected:
    BuzzedState buzzedState;
    ScreenLocalFeedback localFeedback{retainingScreen, visibleTopBar, retainingScreen, buzzedState};
};

TEST_F(SharedTopBarRenderingTest, TheLocalFeedbackOfAnMcqPressKeepsTheNameOfTheAuthSuccess)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"),
                                    ScreenModel{MarkedZonesScreen{"Question", std::vector<std::string>{"un", "deux", "trois", "quatre"}, 2, std::nullopt, "", true, Palette::PlayerColors[0], std::nullopt, MarkedZonesRedraw::Mark}})).Times(1);

    localFeedback.AcknowledgeAnswer('C');
}

// Né vert (`spec:`) : le contrat de US-FW-011 CA-12, du message reçu à l'écran. Un appui garde « Question N », l'accusé du hub met « Réponse enregistrée » à sa place,
// la zone choisie reste en évidence ; sans appui préalable, aucune zone n'est en évidence.
TEST_F(SharedTopBarRenderingTest, TheHubAcknowledgmentAfterATapPutsItsTextAsTheHeaderAndKeepsTheChosenZone)
{
    const std::vector<std::string> fourZones{"un", "deux", "trois", "quatre"};
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"question_index\":2,\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");

    ::testing::InSequence inSequence;
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{MarkedZonesScreen{"Question 3", fourZones, 2, std::nullopt, "", true, Palette::PlayerColors[0], std::nullopt, MarkedZonesRedraw::Mark}})).Times(1);
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{MarkedZonesScreen{"Réponse enregistrée", fourZones, 2, std::nullopt, "", true, Palette::PlayerColors[0], std::nullopt, MarkedZonesRedraw::MarkAndHeader}})).Times(1);

    localFeedback.AcknowledgeAnswer('C');
    handler.OnMessageReceived("{\"type\":\"answer_received\"}");
}

TEST_F(SharedTopBarRenderingTest, TheHubAcknowledgmentWithoutATapHighlightsNoZone)
{
    const std::vector<std::string> fourZones{"un", "deux", "trois", "quatre"};
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"question_index\":2,\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{MarkedZonesScreen{"Réponse enregistrée", fourZones, std::nullopt, std::nullopt, "", false, Palette::PlayerColors[0], std::nullopt, MarkedZonesRedraw::MarkAndHeader}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"answer_received\"}");
}

TEST_F(SharedTopBarRenderingTest, TheLocalFeedbackOfASpeedPressKeepsTheNameOfTheAuthSuccess)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{BuzzSentScreen{"Buzz envoyé", "En attente de confirmation"}})).Times(1);

    localFeedback.AcknowledgeBuzz();
}

TEST_F(SharedTopBarRenderingTest, EveryScreenOfTheGameKeepsTheTopBarFromTheAuthSuccessToTheEnd)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    const TopBar topBar = TopBar::ForAccount("quiz_buzzer_01");

    ::testing::InSequence inSequence;
    EXPECT_CALL(mockScreen, Display(topBar, ScreenModel{ZonesScreen{std::vector<std::string>{"un", "deux", "trois", "quatre"}, "Question"}})).Times(1);
    EXPECT_CALL(mockScreen, Display(topBar, ::testing::VariantWith<MarkedZonesScreen>(::testing::_))).Times(1);
    EXPECT_CALL(mockScreen, Display(topBar, ::testing::VariantWith<MarkedZonesScreen>(::testing::_))).Times(1);
    EXPECT_CALL(mockScreen, Display(topBar, ScreenModel{TimeUpScreen{"Question"}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");
    localFeedback.AcknowledgeAnswer('A');
    handler.OnMessageReceived("{\"type\":\"answer_received\"}");
    handler.OnMessageReceived("{\"type\":\"timer_end\"}");
}

TEST_F(ConnectionLostRenderingTest, AnAuthSuccessDuringTheLossReplacesTheConnectionLostScreenWithTheLinkedTopBar)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();

    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock}})).Times(1);

    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
}

TEST_F(ConnectionLostRenderingTest, TheQuestionIsNotRestoredByTheAuthSuccessAndTheNextLossDimsTheScreenOfTheAuthSuccess)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");
    handler.OnConnectionLost();
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);

    DimmedScreen connected;
    connected.waiting = WaitingScreen{"En attente du maître du jeu", "La partie va bientôt commencer", WaitingSymbol::Kind::Clock};
    EXPECT_CALL(mockScreen, Display(::testing::_, Lost(1, connected))).Times(1);

    handler.OnConnectionLost();
}

// Test `spec:` né vert (US-FW-015 CA-2, décision #135) : le câblage réel de D3 (`game_resumed`, triangle de lecture) jusqu'à la coupure ; le D4 est prouvé par le test voisin.
TEST_F(ConnectionLostRenderingTest, TheLossAfterTheResumedGameDimsTheRingThePlayTriangleTheTitleAndTheSubtitle)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"game_resumed\"}");

    DimmedScreen resumed;
    resumed.waiting = WaitingScreen{"Partie en cours", "En attente d’une question", WaitingSymbol::Kind::Play};
    EXPECT_CALL(mockScreen, Display(::testing::_, Lost(1, resumed))).Times(1);

    handler.OnConnectionLost();
}

TEST_F(ConnectionLostRenderingTest, NothingIsDisplayedWhenTheConnectionClosesBeforeTheFirstAuthSuccess)
{
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionLost();
}

TEST_F(ConnectionLostRenderingTest, NoLinkLostScreenReplacesTheRefusalOfAHaltedNetwork)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnConnectionLost();
    networkHalt.Halt();

    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    handler.OnConnectionAttemptFailed();
}

namespace
{
// Le câblage de `main.cpp` de bout en bout pour le refus du login d'une reconnexion : le rendu passe par `RetainingScreen` puis `TappableZonesScreen`,
// le refus par `LoginOutcomeDisplay` sur `TappableZonesScreen` (hors `RetainingScreen`), et le `401` arrive par le vrai `TokenSessionMessageSender`.
// Seuls l'écran physique, le login asynchrone, l'horloge, la socket et la fermeture du client sont des doublures.
class LoginRefusalOverTheConnectionLostScreenTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockPayloadSocketWriter> mockPayloadSocketWriter;
    ::testing::NiceMock<MockScreen> mockScreen;
    TappableZonesScreen tappableZonesScreen{mockScreen, 800, 480};
    ::testing::NiceMock<MockRegionRedrawer> mockRegionRedrawer;
    RetainingScreen retainingScreen{tappableZonesScreen, mockRegionRedrawer};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    LcdRenderer lcdRenderer{retainingScreen, buzzerBehavior, visibleTopBar, buzzedState, retainingScreen, retainingScreen};
    LoginOutcomeDisplay loginOutcomeDisplay{tappableZonesScreen};
    FakeAsyncLogin login;
    FakeClock clock;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    LoginRefusalHalt loginRefusalHalt{loginOutcomeDisplay, networkHalt};
    ::testing::NiceMock<MockTokenSentListener> mockTokenSentListener;
    TokenSessionMessageSender tokenSessionMessageSender{mockPayloadSocketWriter, MessageSerializer{}, login, clock, 5000, loginRefusalHalt, mockTokenSentListener};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, tokenSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};

    // Une question QCM à l'écran, puis la perte de la connexion établie : l'écran de coupure est affiché, sa tentative est la 1ʳᵉ.
    void LoseTheConnectionWhileTheQuestionIsOnScreen()
    {
        handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
        handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");
        handler.OnConnectionLost();
    }

    // La connexion se rouvre, le login redemandé est refusé (`401`) et `loop()` en recueille le résultat.
    void ReconnectAndGetTheLoginRefused()
    {
        handler.OnConnectionEstablished();
        login.Finish(LoginResult{LoginStatus::InvalidCredentials, ""});
        handler.PollSession();
    }
};
}

TEST_F(LoginRefusalOverTheConnectionLostScreenTest, TheRefusalOfTheLoginOfAReconnectionReplacesTheConnectionLostScreenWithTheFullRefusalScreenUnderTheInitTopBar)
{
    LoseTheConnectionWhileTheQuestionIsOnScreen();

    ::testing::InSequence inSequence;
    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{ScreenPresenter{}.ScreenForLoginRefused()})).Times(1);
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    ReconnectAndGetTheLoginRefused();

    EXPECT_TRUE(tappableZonesScreen.Zones().empty());
}

TEST_F(LoginRefusalOverTheConnectionLostScreenTest, TheRefusalReplacingTheConnectionLostScreenIsTerminalAndNeitherCountedNorOutOfGame)
{
    LoseTheConnectionWhileTheQuestionIsOnScreen();
    // La bibliothèque émet la déconnexion pendant la fermeture du client.
    ON_CALL(mockConnectionCloser, Close()).WillByDefault([this]() { handler.OnConnectionLost(); });
    ReconnectAndGetTheLoginRefused();
    ASSERT_TRUE(networkHalt.IsHalted());

    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    handler.OnConnectionLost();
    handler.OnConnectionLost();

    EXPECT_FALSE(policy.IsEliminated());
    EXPECT_EQ(policy.CurrentAttempt(), 1);
}

TEST(ConnectionEventHandlerSessionTest, ReconnectionSendsAFreshTokenAfterTheHubConfirmedTheAuthentication)
{
    ::testing::NiceMock<MockMessageRenderer> mockMessageRenderer;
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    MockPayloadSocketWriter mockPayloadSocketWriter;
    FakeAsyncLogin login;
    FakeClock clock;
    ::testing::StrictMock<MockLoginRefusalListener> mockLoginRefusalListener;
    ::testing::NiceMock<MockTokenSentListener> mockTokenSentListener;
    TokenSessionMessageSender tokenSessionMessageSender{mockPayloadSocketWriter, MessageSerializer{}, login, clock, 5000, mockLoginRefusalListener, mockTokenSentListener};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockOutOfGameDisplay> mockOutOfGameDisplay;
    ::testing::NiceMock<MockLinkStateDisplay> mockLinkStateDisplay;
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, tokenSessionMessageSender, mockMessageRenderer, mockOutOfGameDisplay, mockLinkStateDisplay, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};
    tokenSessionMessageSender.UpdateToken("login-token");

    handler.OnMessageReceived("{\"type\":\"auth_success\",\"role\":\"buzzer\",\"username\":\"quiz_buzzer_01\",\"expires_in\":3600}");

    handler.OnConnectionLost();
    handler.OnConnectionEstablished();
    login.Finish(LoginResult{LoginStatus::Success, "fresh-token"});

    EXPECT_CALL(mockPayloadSocketWriter, Write("{\"type\":\"auth\",\"token\":\"fresh-token\"}")).Times(1);
    handler.PollSession();
}

TEST(ConnectionEventHandlerSessionTest, LoginRefusedDuringAReconnectionClosesTheConnectionWithoutCountingItsDisconnection)
{
    ::testing::NiceMock<MockMessageRenderer> mockMessageRenderer;
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    ::testing::StrictMock<MockPayloadSocketWriter> mockPayloadSocketWriter;
    FakeAsyncLogin login;
    FakeClock clock;
    ::testing::NiceMock<MockScreen> mockScreen;
    LoginOutcomeDisplay loginOutcomeDisplay{mockScreen};
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    LoginRefusalHalt loginRefusalHalt{loginOutcomeDisplay, networkHalt};
    ::testing::NiceMock<MockTokenSentListener> mockTokenSentListener;
    TokenSessionMessageSender tokenSessionMessageSender{mockPayloadSocketWriter, MessageSerializer{}, login, clock, 5000, loginRefusalHalt, mockTokenSentListener};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockOutOfGameDisplay> mockOutOfGameDisplay;
    ::testing::NiceMock<MockLinkStateDisplay> mockLinkStateDisplay;
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, tokenSessionMessageSender, mockMessageRenderer, mockOutOfGameDisplay, mockLinkStateDisplay, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
    // La bibliothèque émet la déconnexion pendant la fermeture du client.
    ON_CALL(mockConnectionCloser, Close()).WillByDefault([&handler]() { handler.OnConnectionLost(); });

    handler.OnConnectionEstablished();
    login.Finish(LoginResult{LoginStatus::InvalidCredentials, ""});

    EXPECT_CALL(mockConnectionCloser, Close()).Times(1);
    handler.PollSession();

    EXPECT_FALSE(policy.IsEliminated());
}

// Renouvellement de la session (US-FW-007) : un renouvellement par `token_expiring_soon` (CA-5), `token_expired` sans effet (CA-7),
// et l'`auth_success` qui répond à un `auth_refresh` sans effet sur l'écran ni le mode (CA-6).
static const std::string TokenExpiringSoon = "{\"type\":\"token_expiring_soon\"}";
static const std::string AuthSuccess = "{\"type\":\"auth_success\"}";

static auto AnAuthSuccess()
{
    return ::testing::Property(&HubMessage::Type, std::string{"auth_success"});
}

TEST_F(ConnectionEventHandlerTest, TheLossOfTheConnectionTellsTheSessionItsConnectionIsClosed)
{
    EXPECT_CALL(mockSessionMessageSender, OnConnectionClosed()).Times(1);

    handler.OnConnectionLost();
}

TEST_F(ConnectionEventHandlerTest, TheEliminationAbandonsTheLoginInFlight)
{
    EXPECT_CALL(mockSessionMessageSender, Abandon()).Times(1);

    EliminateTheBuzzer();
}

TEST_F(ConnectionEventHandlerTest, ABuzzerNotYetEliminatedAbandonsNothing)
{
    policy.OnAuthSuccess();

    EXPECT_CALL(mockSessionMessageSender, Abandon()).Times(0);

    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnConnectionLost();
}

TEST_F(ConnectionEventHandlerTest, TokenExpiredSendsNothingAndAsksForNoLogin)
{
    EXPECT_CALL(mockSessionMessageSender, SendAuthRefresh()).Times(0);
    EXPECT_CALL(mockSessionMessageSender, SendAuth()).Times(0);

    handler.OnMessageReceived("{\"type\":\"token_expired\"}");
}

TEST_F(ConnectionEventHandlerTest, TokenExpiredLeavesTheArmedModeUntouched)
{
    handler.OnMessageReceived("{\"type\":\"question_open\"}");

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    handler.OnMessageReceived("{\"type\":\"token_expired\"}");
    buzzerBehavior.OnBuzzPressed();
}

TEST_F(ConnectionEventHandlerTest, AuthSuccessAnsweringAnAuthRefreshIsNotRendered)
{
    ON_CALL(mockAcceptedTokenListener, OnAuthSuccess()).WillByDefault(::testing::Return(true));

    EXPECT_CALL(mockMessageRenderer, Apply(AnAuthSuccess())).Times(0);

    handler.OnMessageReceived(AuthSuccess);
}

TEST_F(ConnectionEventHandlerTest, AuthSuccessIsRenderedWhenTheTrackerSaysItAnswersNoAuthRefresh)
{
    ON_CALL(mockAcceptedTokenListener, OnAuthSuccess()).WillByDefault(::testing::Return(false));

    EXPECT_CALL(mockMessageRenderer, Apply(AnAuthSuccess())).Times(1);

    handler.OnMessageReceived(AuthSuccess);
}

TEST_F(ConnectionEventHandlerTest, AuthSuccessAnsweringAnAuthRefreshResetsTheCountOfFailedReconnections)
{
    handler.OnMessageReceived(AuthSuccess);
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionEstablished();
    ON_CALL(mockAcceptedTokenListener, OnAuthSuccess()).WillByDefault(::testing::Return(true));

    handler.OnMessageReceived(AuthSuccess);

    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
    EXPECT_FALSE(policy.IsEliminated());
}

// ---- Le jeton accepté suit ce que dit la connexion (US-FW-021 CA-12, constat 11) ----

TEST_F(ConnectionEventHandlerTest, SignalsTheOpeningOfAConnectionBeforeAskingForTheAuth)
{
    ::testing::InSequence inOrder;
    EXPECT_CALL(mockAcceptedTokenListener, OnConnectionEstablished()).Times(1);
    EXPECT_CALL(mockSessionMessageSender, SendAuth()).Times(1);

    handler.OnConnectionEstablished();
}

TEST_F(ConnectionEventHandlerTest, SignalsTheAuthSuccessAnsweringTheAuthOfTheOpening)
{
    handler.OnConnectionEstablished();

    EXPECT_CALL(mockAcceptedTokenListener, OnAuthSuccess()).Times(1);

    handler.OnMessageReceived(AuthSuccess);
}

TEST_F(ConnectionEventHandlerTest, SignalsEveryAuthSuccessReceived)
{
    EXPECT_CALL(mockAcceptedTokenListener, OnAuthSuccess()).Times(3);

    handler.OnMessageReceived(AuthSuccess);
    handler.OnMessageReceived(AuthSuccess);
    handler.OnMessageReceived(AuthSuccess);
}

TEST_F(ConnectionEventHandlerTest, SignalsNoAuthSuccessForAnotherMessage)
{
    EXPECT_CALL(mockAcceptedTokenListener, OnAuthSuccess()).Times(0);

    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    handler.OnMessageReceived(TokenExpiringSoon);
    handler.OnMessageReceived("{\"type\":\"token_expired\"}");
}

TEST_F(ConnectionEventHandlerTest, SignalsNoAuthSuccessOnceEliminated)
{
    EliminateTheBuzzer();

    EXPECT_CALL(mockAcceptedTokenListener, OnAuthSuccess()).Times(0);

    handler.OnMessageReceived(AuthSuccess);
}

TEST_F(ConnectionEventHandlerTest, SignalsNoOpeningWhenTheConnectionIsLostOrAnAttemptFails)
{
    handler.OnConnectionEstablished();
    EXPECT_CALL(mockAcceptedTokenListener, OnConnectionEstablished()).Times(0);

    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
}

TEST_F(ConnectionEventHandlerTest, AuthSuccessAnsweringAnAuthRefreshLeavesTheArmedModeUntouched)
{
    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    ON_CALL(mockAcceptedTokenListener, OnAuthSuccess()).WillByDefault(::testing::Return(true));

    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);

    handler.OnMessageReceived(AuthSuccess);
    buzzerBehavior.OnBuzzPressed();
}

class ConnectionEventHandlerRenewalRenderingTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    ::testing::NiceMock<MockScreen> mockScreen;
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    testing::NiceMock<MockRetainedZonesEraser> retainedZonesEraser;
    testing::NiceMock<MockCountdownAdjuster> countdownAdjuster;
    LcdRenderer lcdRenderer{mockScreen, buzzerBehavior, visibleTopBar, buzzedState, retainedZonesEraser, countdownAdjuster};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};
};

TEST_F(ConnectionEventHandlerRenewalRenderingTest, AuthSuccessAnsweringAnAuthRefreshChangesNeitherTheScreenNorTheTopBar)
{
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"a\",\"b\",\"c\",\"d\"]}");
    ON_CALL(mockAcceptedTokenListener, OnAuthSuccess()).WillByDefault(::testing::Return(true));

    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    handler.OnMessageReceived(AuthSuccess);
}

TEST_F(ConnectionEventHandlerRenewalRenderingTest, TokenExpiredChangesNeitherTheScreenNorTheTopBar)
{
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"a\",\"b\",\"c\",\"d\"]}");

    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    handler.OnMessageReceived("{\"type\":\"token_expired\"}");
}

class ConnectionEventHandlerRenewalSessionTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockMessageRenderer> mockMessageRenderer;
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    ::testing::StrictMock<MockPayloadSocketWriter> mockPayloadSocketWriter;
    FakeAsyncLogin login;
    FakeClock clock;
    ::testing::StrictMock<MockLoginRefusalListener> mockLoginRefusalListener;
    AcceptedTokenTracker tracker;
    TokenSessionMessageSender tokenSessionMessageSender{mockPayloadSocketWriter, MessageSerializer{}, login, clock, 5000, mockLoginRefusalListener, tracker};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockOutOfGameDisplay> mockOutOfGameDisplay;
    ::testing::NiceMock<MockLinkStateDisplay> mockLinkStateDisplay;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, tokenSessionMessageSender, mockMessageRenderer, mockOutOfGameDisplay, mockLinkStateDisplay, networkHalt, tracker, mockAuthSuccessListener};

    // La connexion est ouverte et authentifiée : le login d'ouverture est terminé, `auth` est parti.
    void AnAuthenticatedConnection()
    {
        EXPECT_CALL(mockPayloadSocketWriter, Write("{\"type\":\"auth\",\"token\":\"opening-token\"}")).Times(1);
        handler.OnConnectionEstablished();
        login.Finish(LoginResult{LoginStatus::Success, "opening-token"});
        handler.PollSession();
        handler.OnMessageReceived(AuthSuccess);
    }
};

TEST_F(ConnectionEventHandlerRenewalSessionTest, TokenExpiringSoonSendsAnAuthRefreshCarryingTheTokenOfAFreshLogin)
{
    AnAuthenticatedConnection();

    handler.OnMessageReceived(TokenExpiringSoon);
    EXPECT_TRUE(login.IsInFlight());
    login.Finish(LoginResult{LoginStatus::Success, "fresh-token"});

    EXPECT_CALL(mockPayloadSocketWriter, Write("{\"type\":\"auth_refresh\",\"token\":\"fresh-token\"}")).Times(1);

    handler.PollSession();
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, ABurstOfTokenExpiringSoonRenewsTheSessionOncePerLoginEnded)
{
    AnAuthenticatedConnection();

    handler.OnMessageReceived(TokenExpiringSoon);
    handler.OnMessageReceived(TokenExpiringSoon);
    handler.OnMessageReceived(TokenExpiringSoon);

    EXPECT_EQ(login.starts, 2);
    login.Finish(LoginResult{LoginStatus::Success, "fresh-1"});
    EXPECT_CALL(mockPayloadSocketWriter, Write("{\"type\":\"auth_refresh\",\"token\":\"fresh-1\"}")).Times(1);
    handler.PollSession();

    handler.OnMessageReceived(TokenExpiringSoon);
    login.Finish(LoginResult{LoginStatus::Success, "fresh-2"});
    EXPECT_CALL(mockPayloadSocketWriter, Write("{\"type\":\"auth_refresh\",\"token\":\"fresh-2\"}")).Times(1);
    handler.PollSession();

    EXPECT_EQ(login.starts, 3);
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, TheSingleAuthSuccessAnsweringTheAuthRefreshOfABurstIsSilentAndTheNextOneIsRendered)
{
    AnAuthenticatedConnection();
    handler.OnMessageReceived(TokenExpiringSoon);
    handler.OnMessageReceived(TokenExpiringSoon);
    login.Finish(LoginResult{LoginStatus::Success, "fresh-token"});
    EXPECT_CALL(mockPayloadSocketWriter, Write("{\"type\":\"auth_refresh\",\"token\":\"fresh-token\"}")).Times(1);
    handler.PollSession();

    EXPECT_CALL(mockMessageRenderer, Apply(AnAuthSuccess())).Times(1);

    handler.OnMessageReceived(AuthSuccess);
    handler.OnMessageReceived(AuthSuccess);
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, TokenExpiringSoonWithAFailedLoginSendsNothingAndStopsNothing)
{
    AnAuthenticatedConnection();

    handler.OnMessageReceived(TokenExpiringSoon);
    login.Finish(LoginResult{LoginStatus::Failed, ""});
    handler.PollSession();

    EXPECT_FALSE(networkHalt.IsHalted());
    EXPECT_FALSE(policy.IsEliminated());
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, TokenExpiringSoonWithARefusedLoginSendsNothingAndStopsNothing)
{
    AnAuthenticatedConnection();

    EXPECT_CALL(mockConnectionCloser, Close()).Times(0);

    handler.OnMessageReceived(TokenExpiringSoon);
    login.Finish(LoginResult{LoginStatus::InvalidCredentials, ""});
    handler.PollSession();

    EXPECT_FALSE(networkHalt.IsHalted());
    EXPECT_FALSE(policy.IsEliminated());
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, TokenExpiringSoonWhoseLoginExceedsFiveSecondsSendsNothingAndStopsNothing)
{
    AnAuthenticatedConnection();

    handler.OnMessageReceived(TokenExpiringSoon);
    clock.Advance(5000);
    handler.PollSession();

    EXPECT_EQ(login.abandons, 1);
    EXPECT_FALSE(networkHalt.IsHalted());
    EXPECT_FALSE(policy.IsEliminated());
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, TokenExpiringSoonReceivedDuringTheOpeningLoginIsIgnored)
{
    handler.OnConnectionEstablished();

    handler.OnMessageReceived(TokenExpiringSoon);

    EXPECT_EQ(login.starts, 1);
    login.Finish(LoginResult{LoginStatus::Success, "opening-token"});
    EXPECT_CALL(mockPayloadSocketWriter, Write("{\"type\":\"auth\",\"token\":\"opening-token\"}")).Times(1);
    handler.PollSession();
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, TheOpeningLoginDoesNotBlockTheReceptionOfMessages)
{
    handler.OnConnectionEstablished();

    EXPECT_CALL(mockMessageRenderer, Apply(::testing::_)).Times(1);

    handler.OnMessageReceived("{\"type\":\"question_choices\"}");
    EXPECT_TRUE(login.IsInFlight());
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, AConnectionClosedDuringTheRenewalLoginReceivesNothingWhenItEnds)
{
    AnAuthenticatedConnection();
    handler.OnMessageReceived(TokenExpiringSoon);

    handler.OnConnectionLost();
    login.Finish(LoginResult{LoginStatus::Success, "late-token"});

    handler.PollSession();
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, AnAuthRefreshNeverSentLeavesTheAuthSuccessOfTheNextConnectionRendered)
{
    AnAuthenticatedConnection();
    handler.OnMessageReceived(TokenExpiringSoon);
    handler.OnConnectionLost();
    login.Finish(LoginResult{LoginStatus::Success, "late-token"});
    handler.PollSession();
    handler.OnConnectionEstablished();
    login.Finish(LoginResult{LoginStatus::Failed, ""});
    EXPECT_CALL(mockPayloadSocketWriter, Write("{\"type\":\"auth\",\"token\":\"late-token\"}")).Times(1);
    handler.PollSession();

    EXPECT_CALL(mockMessageRenderer, Apply(AnAuthSuccess())).Times(1);

    handler.OnMessageReceived(AuthSuccess);
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, ANewConnectionAbandonsTheLoginInFlightAndStartsAFreshOne)
{
    AnAuthenticatedConnection();
    handler.OnMessageReceived(TokenExpiringSoon);
    handler.OnConnectionLost();

    handler.OnConnectionEstablished();

    EXPECT_EQ(login.abandons, 1);
    EXPECT_EQ(login.starts, 3);
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, TheLoginOfTheOpeningIsRefusedWhileTheConnectionIsOpenStopsTheBuzzer)
{
    EXPECT_CALL(mockLoginRefusalListener, OnLoginRefused()).Times(1);

    handler.OnConnectionEstablished();
    login.Finish(LoginResult{LoginStatus::InvalidCredentials, ""});
    handler.PollSession();
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, TheRefusalOfTheLoginOfAClosedConnectionIsIgnored)
{
    handler.OnConnectionEstablished();
    handler.OnConnectionLost();
    login.Finish(LoginResult{LoginStatus::InvalidCredentials, ""});

    EXPECT_CALL(mockLoginRefusalListener, OnLoginRefused()).Times(0);

    handler.PollSession();
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, TheEliminationAbandonsTheLoginInFlightAndNothingIsSentAfterwards)
{
    handler.OnMessageReceived(AuthSuccess);
    handler.OnConnectionEstablished();
    handler.OnConnectionLost();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
    handler.OnConnectionAttemptFailed();
    ASSERT_TRUE(policy.IsEliminated());

    login.Finish(LoginResult{LoginStatus::Success, "abandoned-token"});
    handler.PollSession();

    EXPECT_EQ(login.abandons, 1);
}

TEST_F(ConnectionEventHandlerRenewalSessionTest, TokenExpiredSendsNothingAndAsksForNoLogin)
{
    AnAuthenticatedConnection();

    handler.OnMessageReceived("{\"type\":\"token_expired\"}");

    EXPECT_EQ(login.starts, 1);
}

class InvalidHubTextTest : public ConnectionEventHandlerTest, public ::testing::WithParamInterface<std::string>
{
};

TEST_P(InvalidHubTextTest, IsNotRendered)
{
    EXPECT_CALL(mockMessageRenderer, Apply(::testing::_)).Times(0);

    handler.OnMessageReceived(GetParam());
}

TEST_P(InvalidHubTextTest, ChangesNeitherTheModeNorSendsAnything)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockSessionMessageSender, SendAuth()).Times(0);
    EXPECT_CALL(mockSessionMessageSender, SendAuthRefresh()).Times(0);

    handler.OnMessageReceived(GetParam());
    buzzerBehavior.OnBuzzPressed();
    buzzerBehavior.OnMcqPressed('A');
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

TEST(NetworkHaltTest, ClosesTheConnectionWhenHalted)
{
    MockConnectionCloser mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};

    EXPECT_CALL(mockConnectionCloser, Close()).Times(1);

    networkHalt.Halt();
}

TEST(NetworkHaltTest, IsHaltedOnceHalted)
{
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};

    EXPECT_FALSE(networkHalt.IsHalted());

    networkHalt.Halt();

    EXPECT_TRUE(networkHalt.IsHalted());
}

TEST(NetworkHaltTest, ClosesTheConnectionOnlyOnceWhenHaltedAgain)
{
    MockConnectionCloser mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};

    EXPECT_CALL(mockConnectionCloser, Close()).Times(1);

    networkHalt.Halt();
    networkHalt.Halt();
}

namespace
{
// Le câblage de `main.cpp` pour un envoi qui échoue : le feedback local réel, `RetainingScreen` et `TappableZonesScreen` sous l'écran factice
// (US-FW-002 CA-10, US-FW-003 CA-11). Le joueur appuie par `BuzzerBehavior` ; l'envoi échoue sans coupure signalée.
class UnsentPressRenderingTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    ::testing::NiceMock<MockScreen> mockScreen;
    TappableZonesScreen tappableZonesScreen{mockScreen, 800, 480};
    ::testing::NiceMock<MockRegionRedrawer> mockRegionRedrawer;
    RetainingScreen retainingScreen{tappableZonesScreen, mockRegionRedrawer};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    ScreenLocalFeedback localFeedback{retainingScreen, visibleTopBar, retainingScreen, buzzedState};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, localFeedback};
    LcdRenderer lcdRenderer{retainingScreen, buzzerBehavior, visibleTopBar, buzzedState, retainingScreen, retainingScreen};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};

    const TopBar topBar = TopBar::ForAccount("quiz_buzzer_01");
    const std::vector<std::string> fourZones{"un", "deux", "trois", "quatre"};

    void ArmAnMcqQuestion()
    {
        handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
        handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");
    }
};
}

TEST_F(UnsentPressRenderingTest, AnAnswerThatIsNotSentBringsTheQuestionZonesBackActiveWithNothingChosenAndNoFailureText)
{
    ArmAnMcqQuestion();
    ON_CALL(mockHubMessageSender, SendAnswer('C')).WillByDefault(::testing::Return(false));

    ::testing::InSequence inSequence;
    EXPECT_CALL(mockScreen, Display(topBar, ScreenModel{MarkedZonesScreen{"Question", fourZones, 2, std::nullopt, "", true, Palette::PlayerColors[0], std::nullopt, MarkedZonesRedraw::Mark}})).Times(1);
    EXPECT_CALL(mockScreen, Display(topBar, ScreenModel{ZonesScreen{fourZones, "Question"}})).Times(1);

    buzzerBehavior.OnMcqPressed('C');

    EXPECT_EQ(tappableZonesScreen.Zones().size(), 4u);
    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

TEST_F(UnsentPressRenderingTest, AnAnswerThatIsNotSentBringsBackTheNumberedHeaderOfTheQuestion)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"question_index\":2,\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");
    ON_CALL(mockHubMessageSender, SendAnswer('C')).WillByDefault(::testing::Return(false));

    ::testing::InSequence inSequence;
    EXPECT_CALL(mockScreen, Display(topBar, ScreenModel{MarkedZonesScreen{"Question 3", fourZones, 2, std::nullopt, "", true, Palette::PlayerColors[0], std::nullopt, MarkedZonesRedraw::Mark}})).Times(1);
    EXPECT_CALL(mockScreen, Display(topBar, ScreenModel{ZonesScreen{fourZones, "Question 3"}})).Times(1);

    buzzerBehavior.OnMcqPressed('C');
}

// Né vert (contrat, muté) : du JSON du hub à l'écran, avec les vrais producteurs. 7,4 s après la question, l'appui qui ne part pas montre « 23 s » puis rend la question à « 23 s » : son chrono ne repart pas de 30.
TEST_F(UnsentPressRenderingTest, AnAnswerThatIsNotSentKeepsTheCountdownOfTheQuestionRunning)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"],\"time_limit\":30}");
    retainingScreen.Animate(1000);
    retainingScreen.Animate(8400);
    ON_CALL(mockHubMessageSender, SendAnswer('C')).WillByDefault(::testing::Return(false));
    const Countdown running = Countdown{30, 30}.At(1000).At(8400);
    ASSERT_EQ(running.Seconds(), 23);

    ::testing::InSequence inSequence;
    EXPECT_CALL(mockScreen, Display(topBar, ScreenModel{MarkedZonesScreen{"Question", fourZones, 2, std::nullopt, "", true, Palette::PlayerColors[0], running, MarkedZonesRedraw::Mark}})).Times(1);
    EXPECT_CALL(mockScreen, Display(topBar, ScreenModel{ZonesScreen{fourZones, "Question", running}})).Times(1);

    buzzerBehavior.OnMcqPressed('C');
}

// US-FW-011 CA-8, de la trame à la région redessinée : la question et son choix restent, le chrono seul est recalé.
TEST_F(UnsentPressRenderingTest, ATimerTickAdjustsTheCountdownOfTheQuestionOnScreen)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"],\"time_limit\":30}");
    retainingScreen.Animate(1000);
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    handler.OnMessageReceived("{\"type\":\"timer_tick\",\"remaining_seconds\":25}");

    EXPECT_EQ(retainingScreen.LastScreen(), (ScreenModel{ZonesScreen{fourZones, "Question", Countdown{25, 30}}}));
}

TEST_F(UnsentPressRenderingTest, AnAnswerThatIsSentLeavesTheChosenZoneAndTheZonesInactive)
{
    ArmAnMcqQuestion();

    buzzerBehavior.OnMcqPressed('C');

    EXPECT_TRUE(tappableZonesScreen.Zones().empty());
    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(UnsentPressRenderingTest, ABuzzThatIsNotSentBringsTheOpenQuestionScreenBackWithNoFailureText)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived("{\"type\":\"question_open\",\"title\":\"Quel est le plus long fleuve ?\"}");
    ON_CALL(mockHubMessageSender, SendBuzz()).WillByDefault(::testing::Return(false));

    ::testing::InSequence inSequence;
    EXPECT_CALL(mockScreen, Display(topBar, ScreenModel{BuzzSentScreen{"Buzz envoyé", "En attente de confirmation"}})).Times(1);
    EXPECT_CALL(mockScreen, Display(topBar, ScreenModel{SpeedOpeningScreen{"Question", "Quel est le plus long fleuve ?", "Appuie sur le bouton rouge"}})).Times(1);

    buzzerBehavior.OnBuzzPressed();

    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

TEST_F(UnsentPressRenderingTest, TheConnectionLostScreenAfterAnUnsentAnswerDimsTheQuestionAsItWasAndCountsTheFirstAttempt)
{
    ArmAnMcqQuestion();
    ON_CALL(mockHubMessageSender, SendAnswer('C')).WillByDefault(::testing::Return(false));
    buzzerBehavior.OnMcqPressed('C');

    ConnectionLostScreen lost = std::get<ConnectionLostScreen>(ScreenPresenter{}.ScreenForConnectionLost(1));
    lost.dimmed = DimmedScreen{"", fourZones, std::nullopt};
    EXPECT_CALL(mockScreen, Display(topBar.WithLinkCut(), ScreenModel{lost})).Times(1);

    handler.OnConnectionLost();
}

// `game_completed` de bout en bout, câblage de `main.cpp` (US-FW-018 CA-2, CA-6, CA-7) : le message JSON du hub, lu puis rendu et aiguillé.
class GameCompletedWiringTest : public ConnectionLostRenderingTest
{
protected:
    const TopBar topBar = TopBar::ForAccount("quiz_buzzer_01");
    const char *const gameCompleted =
        "{\"type\":\"game_completed\",\"ranking\":["
        "{\"rank\":1,\"participant_name\":\"Camille\",\"cumulative_score\":195,\"total_time_ms\":42000},"
        "{\"rank\":2,\"participant_name\":\"Louis\",\"cumulative_score\":120,\"total_time_ms\":51000}]}";
    const ScreenModel podium = PodiumScreen{"Classement final", {{1, "Camille", 195}, {2, "Louis", 120}}};

    void ArmAnMcqQuestion()
    {
        handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
        handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");
    }

    void ArmASpeedQuestion()
    {
        handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
        handler.OnMessageReceived("{\"type\":\"question_open\",\"title\":\"Quel est le plus long fleuve ?\"}");
    }
};

TEST_F(GameCompletedWiringTest, AnArmedMcqBuzzerShowsThePodiumAndIsDisarmedWithoutSendingAnything)
{
    ArmAnMcqQuestion();
    ASSERT_TRUE(buzzerBehavior.IsArmed());
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockScreen, Display(topBar, podium)).Times(1);

    handler.OnMessageReceived(gameCompleted);

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(GameCompletedWiringTest, AnArmedSpeedBuzzerShowsThePodiumAndIsDisarmedWithoutSendingAnything)
{
    ArmASpeedQuestion();
    ASSERT_TRUE(buzzerBehavior.IsArmed());
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockScreen, Display(topBar, podium)).Times(1);

    handler.OnMessageReceived(gameCompleted);

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

// Constat 5 de US-FW-018 : le dispatcher ne reçoit que le type, un `game_completed` inexploitable laisse l'écran inchangé mais désarme quand même.
TEST_F(GameCompletedWiringTest, AGameCompletedWithoutUsableRankingLeavesTheScreenUnchangedButStillDisarmsTheBuzzer)
{
    ArmAnMcqQuestion();
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    handler.OnMessageReceived("{\"type\":\"game_completed\",\"ranking\":[]}");

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

// Tout message qui produit un écran remplace le podium, un second `game_completed` compris (US-FW-018 CA-7).
TEST_F(GameCompletedWiringTest, ASecondGameCompletedReplacesThePodium)
{
    ArmAnMcqQuestion();
    handler.OnMessageReceived(gameCompleted);

    const ScreenModel secondPodium = PodiumScreen{"Classement final", {{1, "Inès", 300}}};
    EXPECT_CALL(mockScreen, Display(topBar, secondPodium)).Times(1);

    handler.OnMessageReceived("{\"type\":\"game_completed\",\"ranking\":[{\"rank\":1,\"participant_name\":\"Inès\",\"cumulative_score\":300,\"total_time_ms\":1}]}");
}

TEST_F(GameCompletedWiringTest, TheConnectionLostScreenAfterThePodiumDimsItsRows)
{
    ArmAnMcqQuestion();
    handler.OnMessageReceived(gameCompleted);
    DimmedScreen dimmed;
    dimmed.podium = {{1, "Camille", 195}, {2, "Louis", 120}};

    EXPECT_CALL(mockScreen, Display(topBar.WithLinkCut(), Lost(1, dimmed))).Times(1);

    handler.OnConnectionLost();
}

// `game_started` de bout en bout, câblage de `main.cpp` (US-FW-019 CA-2 à CA-5) : le message JSON du hub, lu puis rendu et aiguillé. Nés verts (contrats), mutés dans la PR.
class GameStartedWiringTest : public ConnectionLostRenderingTest
{
protected:
    const TopBar topBar = TopBar::ForAccount("quiz_buzzer_01");
    // Le format du hub, `player_count` compris : le firmware l'ignore (décision #137 D6).
    const char *const gameStarted = "{\"type\":\"game_started\",\"quiz_name\":\"Culture générale saison 1\",\"question_count\":12,\"player_count\":4}";
    const ScreenModel gameIntro = GameIntroScreen{"Culture générale saison 1", "12 questions"};

    void ArmAnMcqQuestion()
    {
        handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
        handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");
    }

    void ArmASpeedQuestion()
    {
        handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
        handler.OnMessageReceived("{\"type\":\"question_open\",\"title\":\"Quel est le plus long fleuve ?\"}");
    }
};

TEST_F(GameStartedWiringTest, AnArmedMcqBuzzerShowsTheGameIntroAndIsDisarmedWithoutSendingAnything)
{
    ArmAnMcqQuestion();
    ASSERT_TRUE(buzzerBehavior.IsArmed());
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockScreen, Display(topBar, gameIntro)).Times(1);

    handler.OnMessageReceived(gameStarted);

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(GameStartedWiringTest, AnArmedSpeedBuzzerShowsTheGameIntroAndIsDisarmedWithoutSendingAnything)
{
    ArmASpeedQuestion();
    ASSERT_TRUE(buzzerBehavior.IsArmed());
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockScreen, Display(topBar, gameIntro)).Times(1);

    handler.OnMessageReceived(gameStarted);

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

// Constat 7 de US-FW-019 : le dispatcher ne reçoit que le type, un `game_started` inexploitable laisse l'écran inchangé mais désarme quand même.
TEST_F(GameStartedWiringTest, AGameStartedWithoutUsableFieldsLeavesTheScreenUnchangedButStillDisarmsTheBuzzer)
{
    ArmAnMcqQuestion();
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    handler.OnMessageReceived("{\"type\":\"game_started\",\"quiz_name\":\"\",\"question_count\":0}");

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

// Tout message qui produit un écran remplace D5 (US-FW-019 CA-5) : un second `game_started`, puis la première question, sans minuterie.
TEST_F(GameStartedWiringTest, ASecondGameStartedReplacesTheGameIntro)
{
    ArmAnMcqQuestion();
    handler.OnMessageReceived(gameStarted);

    EXPECT_CALL(mockScreen, Display(topBar, ScreenModel{GameIntroScreen{"Autre quiz", "10 questions"}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"game_started\",\"quiz_name\":\"Autre quiz\",\"question_count\":10}");
}

TEST_F(GameStartedWiringTest, TheFirstQuestionReplacesTheGameIntro)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived(gameStarted);

    EXPECT_CALL(mockScreen, Display(topBar, ScreenModel{QuestionTitleScreen{"Question 1", "Quelle est la capitale ?"}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"question_title\",\"question_index\":0,\"title\":\"Quelle est la capitale ?\"}");
}

TEST_F(GameStartedWiringTest, ATimerTickLeavesTheGameIntroOnScreen)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived(gameStarted);
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    handler.OnMessageReceived("{\"type\":\"timer_tick\",\"remaining_seconds\":25}");
}

// `intermediate_ranking` de bout en bout, câblage de `main.cpp` (US-FW-017 CA-1, CA-2, CA-4, CA-5) : le message JSON du hub, tel qu'il est attendu (`participant_order` et `buzzer_username` `null` compris), lu puis rendu et aiguillé.
// Nés verts (contrats), mutés dans la PR.
namespace
{
const char *const AuthSuccessOfQuizBuzzer05 = "{\"type\":\"auth_success\",\"role\":\"buzzer\",\"username\":\"quiz_buzzer_05\",\"expires_in\":3600}";
}

class IntermediateRankingWiringTest : public ConnectionLostRenderingTest
{
protected:
    const TopBar topBar = TopBar::ForAccount("quiz_buzzer_05");
    const char *const intermediateRanking =
        "{\"type\":\"intermediate_ranking\",\"ranking\":["
        "{\"rank\":1,\"participant_name\":\"Alice\",\"participant_order\":3,\"buzzer_username\":\"quiz_buzzer_03\",\"cumulative_score\":50,\"total_time_ms\":1234},"
        "{\"rank\":2,\"participant_name\":\"Bob\",\"participant_order\":1,\"buzzer_username\":\"quiz_buzzer_01\",\"cumulative_score\":40,\"total_time_ms\":1500},"
        "{\"rank\":3,\"participant_name\":\"Chloé\",\"participant_order\":2,\"buzzer_username\":\"quiz_buzzer_02\",\"cumulative_score\":30,\"total_time_ms\":1600},"
        "{\"rank\":4,\"participant_name\":\"David\",\"participant_order\":5,\"buzzer_username\":null,\"cumulative_score\":20,\"total_time_ms\":1700},"
        "{\"rank\":5,\"participant_name\":\"Emma\",\"participant_order\":4,\"buzzer_username\":\"quiz_buzzer_05\",\"cumulative_score\":10,\"total_time_ms\":1800}]}";
    const ScreenModel ranking = RankingScreen{"Classement provisoire", {{1, "Alice", 50}, {2, "Bob", 40}, {3, "Chloé", 30}}, RankingRow{5, "Emma", 10}};

    void ArmAnMcqQuestion()
    {
        handler.OnMessageReceived(AuthSuccessOfQuizBuzzer05);
        handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");
    }

    void ArmASpeedQuestion()
    {
        handler.OnMessageReceived(AuthSuccessOfQuizBuzzer05);
        handler.OnMessageReceived("{\"type\":\"question_open\",\"title\":\"Quel est le plus long fleuve ?\"}");
    }
};

TEST_F(IntermediateRankingWiringTest, AnInertBuzzerShowsTheRankingWithItsOwnRowAndStaysInert)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer05);
    EXPECT_CALL(mockHubMessageSender, SendAnswer(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);
    EXPECT_CALL(mockScreen, Display(topBar, ranking)).Times(1);

    handler.OnMessageReceived(intermediateRanking);

    EXPECT_FALSE(buzzerBehavior.IsArmed());
}

TEST_F(IntermediateRankingWiringTest, AnArmedMcqBuzzerIgnoresItAndStaysArmed)
{
    ArmAnMcqQuestion();
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    handler.OnMessageReceived(intermediateRanking);

    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

TEST_F(IntermediateRankingWiringTest, AnArmedSpeedBuzzerIgnoresItAndStaysArmed)
{
    ArmASpeedQuestion();
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    handler.OnMessageReceived(intermediateRanking);

    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

// Un buzzer qui s'est connecté après le démarrage de la partie (aucune ligne ne porte son `username`) voit les trois premières lignes, sans sa place (US-FW-017 CA-8).
TEST_F(IntermediateRankingWiringTest, ABuzzerOfNoRowShowsTheFirstThreeRowsOnly)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\",\"username\":\"quiz_buzzer_09\"}");
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_09"), ScreenModel{RankingScreen{"Classement provisoire", {{1, "Alice", 50}, {2, "Bob", 40}, {3, "Chloé", 30}}}})).Times(1);

    handler.OnMessageReceived(intermediateRanking);
}

// Une reconnexion change le compte retenu : le classement suivant reconnaît le nouveau `username` (US-FW-017 CA-4, `auth_success` de la dernière connexion).
TEST_F(IntermediateRankingWiringTest, TheUsernameOfTheLatestAuthSuccessIsTheOneRecognized)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer05);
    handler.OnMessageReceived("{\"type\":\"auth_success\",\"username\":\"quiz_buzzer_01\"}");
    EXPECT_CALL(mockScreen, Display(TopBar::ForAccount("quiz_buzzer_01"), ScreenModel{RankingScreen{"Classement provisoire", {{1, "Alice", 50}, {2, "Bob", 40}, {3, "Chloé", 30}}}})).Times(1);

    handler.OnMessageReceived(intermediateRanking);
}

namespace
{
// Le câblage de `main.cpp` pour l'état « ce buzzer a buzzé » (US-FW-012 CA-7) : le feedback local réel le pose à l'appui, le rendu réel le lit
// à un `question_result` SPEED (US-FW-013 CA-8, CA-9), un seul `BuzzedState` partagé. Le joueur appuie par `BuzzerBehavior`.
class BuzzedStateWiringTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    ::testing::NiceMock<MockScreen> mockScreen;
    ::testing::NiceMock<MockRegionRedrawer> mockRegionRedrawer;
    RetainingScreen retainingScreen{mockScreen, mockRegionRedrawer};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    ScreenLocalFeedback localFeedback{retainingScreen, visibleTopBar, retainingScreen, buzzedState};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, localFeedback};
    LcdRenderer lcdRenderer{retainingScreen, buzzerBehavior, visibleTopBar, buzzedState, retainingScreen, retainingScreen};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};

    const std::string questionOpen{"{\"type\":\"question_open\",\"title\":\"Quel est le plus long fleuve ?\"}"};
    const std::string notCorrectSpeedResult{"{\"type\":\"question_result\",\"correct_answer\":\"La Loire\",\"correct\":false}"};

    // « X a buzzé » (US-FW-012 CA-9) : le bandeau d'état, avec le titre retenu de l'écran d'ouverture (aucun, avant tout `question_open`), sans pied (décision #115).
    static ScreenModel WhoBuzzed(const std::string &name, const std::string &title = "")
    {
        return StatusBannerScreen{name, " a buzzé", title, ""};
    }

    void ExpectTheVerdictOfTheNextNotCorrectSpeedResult(const std::string &verdict, SpeedVerdict kind)
    {
        EXPECT_CALL(mockScreen, Display(::testing::_, ScreenModel{SpeedResultScreen{verdict, "Bonne réponse", "La Loire", kind}})).Times(1);
        handler.OnMessageReceived(notCorrectSpeedResult);
    }
};
}

TEST_F(BuzzedStateWiringTest, AFreshBuzzerThatPressedShowsRateOnANotCorrectSpeedResult)
{
    handler.OnMessageReceived(questionOpen);
    buzzerBehavior.OnBuzzPressed();

    ExpectTheVerdictOfTheNextNotCorrectSpeedResult("Raté", SpeedVerdict::Missed);
}

TEST_F(BuzzedStateWiringTest, ABuzzerThatDidNotPressShowsQuestionTermineeOnANotCorrectSpeedResult)
{
    handler.OnMessageReceived(questionOpen);

    ExpectTheVerdictOfTheNextNotCorrectSpeedResult("Question terminée", SpeedVerdict::Over);
}

TEST_F(BuzzedStateWiringTest, TheNextQuestionOpenForgetsThatTheBuzzerBuzzed)
{
    handler.OnMessageReceived(questionOpen);
    buzzerBehavior.OnBuzzPressed();
    handler.OnMessageReceived(notCorrectSpeedResult);
    handler.OnMessageReceived(questionOpen);

    ExpectTheVerdictOfTheNextNotCorrectSpeedResult("Question terminée", SpeedVerdict::Over);
}

// Limite assumée (décision #26) : une reconnexion en cours de question efface l'état, le joueur qui avait buzzé voit « Question terminée ».
TEST_F(BuzzedStateWiringTest, TheAuthSuccessOfAReconnectionForgetsThatTheBuzzerBuzzed)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived(questionOpen);
    buzzerBehavior.OnBuzzPressed();
    handler.OnConnectionLost();
    handler.OnConnectionEstablished();
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);

    ExpectTheVerdictOfTheNextNotCorrectSpeedResult("Question terminée", SpeedVerdict::Over);
}

// Nés verts (contrat, US-FW-012 CA-7) : `buzz_unlocked` ne remet pas l'état à faux ; l'`auth_success` qui répond à un `auth_refresh` ne l'efface pas (US-FW-007 CA-6).
TEST_F(BuzzedStateWiringTest, ABuzzUnlockedAfterThePressKeepsThatTheBuzzerBuzzed)
{
    handler.OnMessageReceived(questionOpen);
    buzzerBehavior.OnBuzzPressed();
    handler.OnMessageReceived("{\"type\":\"buzz_unlocked\"}");

    ExpectTheVerdictOfTheNextNotCorrectSpeedResult("Raté", SpeedVerdict::Missed);
}

TEST_F(BuzzedStateWiringTest, TheAuthSuccessAnsweringAnAuthRefreshKeepsThatTheBuzzerBuzzed)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived(questionOpen);
    buzzerBehavior.OnBuzzPressed();
    ON_CALL(mockAcceptedTokenListener, OnAuthSuccess()).WillByDefault(::testing::Return(true));
    handler.OnMessageReceived(AuthSuccess);

    ExpectTheVerdictOfTheNextNotCorrectSpeedResult("Raté", SpeedVerdict::Missed);
}

// Le titre et le numéro du dernier `question_open` (US-FW-012 CA-7, CA-11), de bout en bout : le vrai `BuzzerBehavior` rend le buzzer Inerte après l'appui,
// le vrai `ConnectionEventHandler` retient la réponse à un `auth_refresh` avant le rendu.
class RetainedQuestionWiringTest : public BuzzedStateWiringTest
{
protected:
    const std::string numberedQuestionOpen{"{\"type\":\"question_open\",\"question_index\":2,\"title\":\"Quel est le plus long fleuve de France ?\"}"};
    const ScreenModel opening = SpeedOpeningScreen{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge"};
    const ScreenModel emptyOpening = SpeedOpeningScreen{"Question", "", "Appuie sur le bouton rouge"};
    // Le `buzz_unlocked` de 12 s restantes rouvre l'écran avec son chrono (US-FW-012 CA-11, décision #246) ; le `question_open` sans `time_limit` n'en donne pas le total : l'anneau est plein.
    const ScreenModel openingWithTwelveSeconds = SpeedOpeningScreen{"Question 3", "Quel est le plus long fleuve de France ?", "Appuie sur le bouton rouge", Countdown{12, 12}};
};

TEST_F(RetainedQuestionWiringTest, ALoserOfTheRaceIsArmedAgainOnTheOpeningScreenOfTheQuestion)
{
    handler.OnMessageReceived(numberedQuestionOpen);
    buzzerBehavior.OnBuzzPressed();

    EXPECT_CALL(mockScreen, Display(::testing::_, openingWithTwelveSeconds)).Times(1);

    handler.OnMessageReceived("{\"type\":\"buzz_unlocked\",\"remaining_seconds\":12}");
    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

TEST_F(RetainedQuestionWiringTest, TheAuthSuccessOfAReconnectionForgetsTheQuestion)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived(numberedQuestionOpen);
    buzzerBehavior.OnBuzzPressed();
    handler.OnConnectionLost();
    handler.OnConnectionEstablished();
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);

    EXPECT_CALL(mockScreen, Display(::testing::_, emptyOpening)).Times(1);

    handler.OnMessageReceived("{\"type\":\"buzz_unlocked\"}");
}

// L'`auth_success` qui répond à un `auth_refresh` n'arrive pas jusqu'au rendu (US-FW-007 CA-6) : la question est conservée.
TEST_F(RetainedQuestionWiringTest, TheAuthSuccessAnsweringAnAuthRefreshKeepsTheQuestion)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived(numberedQuestionOpen);
    buzzerBehavior.OnBuzzPressed();
    ON_CALL(mockAcceptedTokenListener, OnAuthSuccess()).WillByDefault(::testing::Return(true));
    handler.OnMessageReceived(AuthSuccess);

    EXPECT_CALL(mockScreen, Display(::testing::_, opening)).Times(1);

    handler.OnMessageReceived("{\"type\":\"buzz_unlocked\"}");
}

// Le buzzer invalidé pour la question (US-FW-012 CA-17, US-FW-003 CA-13, décision #112), de bout en bout : le vrai `BuzzerBehavior` porte le drapeau, le vrai
// `LcdRenderer` le lit, le vrai `ConnectionEventHandler` rend puis aiguille. Nés verts (contrat) : leurs unités sont prouvées ailleurs ; ils prouvent l'ordre
// « rendre puis aiguiller » (`buzz_invalidated` est rendu avant que le drapeau soit posé, `question_open` et `auth_success` avant qu'il soit remis à faux).
class InvalidatedBuzzerWiringTest : public BuzzedStateWiringTest
{
protected:
    const std::string buzzInvalidated{"{\"type\":\"buzz_invalidated\"}"};
    const std::string buzzLocked{"{\"type\":\"buzz_locked\",\"buzzer_username\":\"quiz_buzzer_02\",\"participant_name\":\"Julien\"}"};
    const std::string buzzUnlocked{"{\"type\":\"buzz_unlocked\"}"};
    const std::string timerEnd{"{\"type\":\"timer_end\"}"};

    void PressAndGetInvalidated()
    {
        handler.OnMessageReceived(questionOpen);
        buzzerBehavior.OnBuzzPressed();
        EXPECT_CALL(mockScreen, Display(::testing::_, ScreenModel{TextScreen{ExpectedTexts::Elimination()}})).Times(1);
        handler.OnMessageReceived(buzzInvalidated);
        ::testing::Mock::VerifyAndClearExpectations(&mockScreen);
    }

    void ExpectNoScreenFromNowOn()
    {
        EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);
    }
};

TEST_F(InvalidatedBuzzerWiringTest, KeepsTheEliminationScreenAndStaysInertUntilTheQuestionResult)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);
    PressAndGetInvalidated();
    ExpectNoScreenFromNowOn();

    handler.OnMessageReceived(buzzLocked);
    handler.OnMessageReceived(buzzUnlocked);
    buzzerBehavior.OnBuzzPressed();
    handler.OnMessageReceived(buzzLocked);
    handler.OnMessageReceived(timerEnd);
    buzzerBehavior.OnBuzzPressed();

    EXPECT_FALSE(buzzerBehavior.IsArmed());
    ::testing::Mock::VerifyAndClearExpectations(&mockScreen);
    ExpectTheVerdictOfTheNextNotCorrectSpeedResult("Raté", SpeedVerdict::Missed);
}

TEST_F(InvalidatedBuzzerWiringTest, TheNextQuestionOpenGivesTheBuzzerItsPlaceBack)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(1);
    PressAndGetInvalidated();
    handler.OnMessageReceived(questionOpen);

    EXPECT_CALL(mockScreen, Display(::testing::_, WhoBuzzed("Julien", "Quel est le plus long fleuve ?"))).Times(1);

    handler.OnMessageReceived(buzzLocked);
}

TEST_F(InvalidatedBuzzerWiringTest, TheAuthSuccessOfAReconnectionForgetsTheInvalidation)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    PressAndGetInvalidated();
    handler.OnConnectionLost();
    handler.OnConnectionEstablished();
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);

    EXPECT_CALL(mockScreen, Display(::testing::_, WhoBuzzed("Julien"))).Times(1);

    handler.OnMessageReceived(buzzLocked);
}

TEST_F(InvalidatedBuzzerWiringTest, TheAuthSuccessAnsweringAnAuthRefreshKeepsTheInvalidation)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    PressAndGetInvalidated();
    ON_CALL(mockAcceptedTokenListener, OnAuthSuccess()).WillByDefault(::testing::Return(true));
    handler.OnMessageReceived(AuthSuccess);

    ExpectNoScreenFromNowOn();

    handler.OnMessageReceived(buzzLocked);
}

TEST_F(InvalidatedBuzzerWiringTest, ALoserOfTheRaceThatWasNotInvalidatedSeesWhoBuzzedThenIsArmedAgain)
{
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(2);
    handler.OnMessageReceived(questionOpen);
    buzzerBehavior.OnBuzzPressed();

    EXPECT_CALL(mockScreen, Display(::testing::_, WhoBuzzed("Julien", "Quel est le plus long fleuve ?"))).Times(1);
    handler.OnMessageReceived(buzzLocked);
    ::testing::Mock::VerifyAndClearExpectations(&mockScreen);

    EXPECT_CALL(mockScreen, Display(::testing::_, ScreenModel{SpeedOpeningScreen{"Question", "Quel est le plus long fleuve ?", "Appuie sur le bouton rouge"}})).Times(1);
    EXPECT_CALL(mockScreen, Display(::testing::_, ScreenModel{BuzzSentScreen{"Buzz envoyé", "En attente de confirmation"}})).Times(1);
    handler.OnMessageReceived(buzzUnlocked);
    buzzerBehavior.OnBuzzPressed();
}

struct WhoBuzzedCase
{
    std::string json;
    std::string name;
};

class WhoBuzzedWiringTest : public BuzzedStateWiringTest, public ::testing::WithParamInterface<WhoBuzzedCase>
{
};

TEST_P(WhoBuzzedWiringTest, ShowsTheParticipantNameOrFallsBackOnTheAccount)
{
    EXPECT_CALL(mockScreen, Display(::testing::_, WhoBuzzed(GetParam().name))).Times(1);

    handler.OnMessageReceived(GetParam().json);
}

INSTANTIATE_TEST_SUITE_P(
    BuzzLockedNames,
    WhoBuzzedWiringTest,
    ::testing::Values(
        WhoBuzzedCase{"{\"type\":\"buzz_locked\",\"buzzer_username\":\"quiz_buzzer_02\",\"participant_name\":\"Julien\"}", "Julien"},
        WhoBuzzedCase{"{\"type\":\"buzz_locked\",\"buzzer_username\":\"quiz_buzzer_02\"}", "quiz_buzzer_02"},
        WhoBuzzedCase{"{\"type\":\"buzz_locked\",\"buzzer_username\":\"quiz_buzzer_02\",\"participant_name\":42}", "quiz_buzzer_02"},
        WhoBuzzedCase{"{\"type\":\"buzz_locked\",\"participant_name\":\"Julien\"}", "Julien"}));

// Bout en bout (US-FW-012 CA-8, décision #115) : le titre de `question_open` revient dans le bandeau d'état de « À toi ! » ; celui de « X a buzzé » est dans `InvalidatedBuzzerWiringTest`.
TEST_F(BuzzedStateWiringTest, YourTurnShowsTheBannerWithTheTitleOfTheQuestionAndTheAnswerAloudFooter)
{
    handler.OnMessageReceived(questionOpen);
    buzzerBehavior.OnBuzzPressed();

    EXPECT_CALL(mockScreen, Display(::testing::_, ScreenModel{StatusBannerScreen{"", "À toi !", "Quel est le plus long fleuve ?", "Réponds à voix haute"}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"buzz_accepted\"}");
}

// Né vert (contrat, US-FW-013 CA-7) : `correct: true` fait foi, l'état « a buzzé » n'est pas lu ; feedback local réel et rendu réel.
TEST_F(BuzzedStateWiringTest, ACorrectSpeedResultShowsValideAfterThePress)
{
    handler.OnMessageReceived(questionOpen);
    buzzerBehavior.OnBuzzPressed();

    EXPECT_CALL(mockScreen, Display(::testing::_, ScreenModel{SpeedResultScreen{"Validé", "Bonne réponse", "La Loire", SpeedVerdict::Validated}})).Times(1);

    handler.OnMessageReceived("{\"type\":\"question_result\",\"correct_answer\":\"La Loire\",\"correct\":true}");
}

// Les sons système de bout en bout (US-FW-021 CA-1, CA-2, CA-5, CA-6) : le vrai `ConnectionEventHandler` lit le message, le vrai dispatcher l'aiguille vers la vraie file,
// un lecteur factice les joue. Nés verts (contrat) sauf la lecture d'un message exploitable : leurs unités sont prouvées dans `test_sound` et `test_dispatch`.
class SoundWiringTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockMessageRenderer> mockMessageRenderer;
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    FakeSoundPlayer player;
    SoundQueue queue{player};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior, queue};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockOutOfGameDisplay> mockOutOfGameDisplay;
    ::testing::NiceMock<MockLinkStateDisplay> mockLinkStateDisplay;
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, mockMessageRenderer, mockOutOfGameDisplay, mockLinkStateDisplay, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};

    static std::string PlayMessage(const std::string &soundId)
    {
        return "{\"type\":\"play_system_sound\",\"sound_id\":\"" + soundId + "\"}";
    }
};

TEST_F(SoundWiringTest, AUsablePlayMessageIsPlayed)
{
    handler.OnMessageReceived(PlayMessage("GAME_START"));

    EXPECT_EQ(player.attempts, (std::vector<std::string>{"GAME_START"}));
}

class UnusablePlayMessageTest : public SoundWiringTest, public ::testing::WithParamInterface<std::string>
{
};

TEST_P(UnusablePlayMessageTest, IsIgnoredInItsEntirety)
{
    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    EXPECT_CALL(mockMessageRenderer, Apply(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    handler.OnMessageReceived("{\"type\":\"play_system_sound\"" + GetParam() + "}");

    EXPECT_TRUE(player.attempts.empty());
    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

INSTANTIATE_TEST_SUITE_P(
    EachWayASoundIdCanBeUnusable,
    UnusablePlayMessageTest,
    ::testing::Values(
        std::string{""}, std::string{",\"sound_id\":null"}, std::string{",\"sound_id\":7"}, std::string{",\"sound_id\":\"\""},
        std::string{",\"sound_id\":\"UNKNOWN\""}, std::string{",\"sound_id\":\"buzz_pressed\""}, std::string{",\"sound_id\":\"BUZZ_PRESSED \""}));

TEST_F(SoundWiringTest, TheEliminationCutsTheCurrentSoundAndNoMessageIsPlayedAfterwards)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    handler.OnMessageReceived(PlayMessage("WAITING"));
    handler.OnMessageReceived(PlayMessage("BUZZ_LOCKED"));

    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnConnectionLost();
    handler.OnMessageReceived(PlayMessage("GAME_END"));
    player.Finish();
    queue.Advance();

    ASSERT_TRUE(policy.IsEliminated());
    EXPECT_EQ(player.stops, 2);
    EXPECT_FALSE(player.IsPlaying());
    EXPECT_EQ(player.attempts, (std::vector<std::string>{"WAITING", "BUZZ_LOCKED"}));
}

TEST_F(SoundWiringTest, TheLossOfTheLinkEmptiesTheQueueButLetsTheCurrentSoundFinishAndTheNextOnesPlayAfterTheReconnection)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnMessageReceived(PlayMessage("BUZZ_PRESSED"));
    handler.OnMessageReceived(PlayMessage("BUZZ_LOCKED"));

    handler.OnConnectionLost();

    EXPECT_EQ(player.stops, 0);
    EXPECT_TRUE(player.IsPlaying());

    player.Finish();
    queue.Advance();
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnMessageReceived(PlayMessage("GAME_START"));

    EXPECT_EQ(player.attempts, (std::vector<std::string>{"BUZZ_PRESSED", "GAME_START"}));
}

// US-FW-021 CA-7 de bout en bout : le `question_media` de type `sound` reçu par un buzzer Inerte est lu à son `url`, telle que le hub l'a écrite.
TEST_F(SoundWiringTest, TheSoundOfAQuestionIsPlayedFromTheUrlOfTheHub)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");

    handler.OnMessageReceived("{\"type\":\"question_media\",\"question_index\":4,\"media\":\"sound\",\"url\":\"http://192.168.1.10:3000/media/q5.wav\"}");

    EXPECT_EQ(player.urlAttempts, (std::vector<std::string>{"http://192.168.1.10:3000/media/q5.wav"}));
}

// US-FW-021 CA-1 de bout en bout : le jingle du hub (`play_sound_url`, au format `{type, sound_id, url}`) reçu par un buzzer armé est lu à son `url`,
// telle que le hub l'a écrite ; le mode reste armé.
TEST_F(SoundWiringTest, TheJingleOfTheHubIsPlayedFromItsUrl)
{
    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    handler.OnMessageReceived("{\"type\":\"question_open\"}");

    handler.OnMessageReceived("{\"type\":\"play_sound_url\",\"sound_id\":\"0193b5e2-7c4a-7d1e-9f3a-2b8c4d6e1f70\","
                              "\"url\":\"http://192.168.1.10:3000/uploads/sounds/0193b5e2-7c4a-7d1e-9f3a-2b8c4d6e1f70.wav\"}");

    EXPECT_EQ(player.urlAttempts, (std::vector<std::string>{"http://192.168.1.10:3000/uploads/sounds/0193b5e2-7c4a-7d1e-9f3a-2b8c4d6e1f70.wav"}));
    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

// US-FW-021 CA-2 de bout en bout : un jingle sans `url` exploitable est ignoré en entier : ni rendu, ni son, l'ambiance en cours n'est pas coupée, le mode reste armé.
class UnusableJingleMessageTest : public SoundWiringTest, public ::testing::WithParamInterface<std::string>
{
};

TEST_P(UnusableJingleMessageTest, IsIgnoredInItsEntirety)
{
    handler.OnMessageReceived("{\"type\":\"question_open\"}");
    handler.OnMessageReceived(PlayMessage("WAITING"));
    EXPECT_CALL(mockMessageRenderer, Apply(::testing::_)).Times(0);
    EXPECT_CALL(mockHubMessageSender, SendBuzz()).Times(0);

    handler.OnMessageReceived("{\"type\":\"play_sound_url\",\"sound_id\":\"0193b5e2-7c4a-7d1e-9f3a-2b8c4d6e1f70\"" + GetParam() + "}");
    queue.Advance();

    EXPECT_EQ(player.attempts, (std::vector<std::string>{"WAITING"}));
    EXPECT_EQ(player.stops, 0);
    EXPECT_TRUE(buzzerBehavior.IsArmed());
}

INSTANTIATE_TEST_SUITE_P(
    EachWayAJingleUrlCanBeUnusable,
    UnusableJingleMessageTest,
    ::testing::Values(std::string{""}, std::string{",\"url\":null"}, std::string{",\"url\":7"}, std::string{",\"url\":\"\""}));

// Les propositions retenues sous un résultat MCQ (US-FW-013 CA-5, CA-6) : le câblage réel du rendu (`LcdRenderer`, `RetainingScreen`, `TappableZonesScreen`) derrière le vrai `ConnectionEventHandler`,
// avec un écran simulé. Nés verts (contrat) : leurs unités sont prouvées ailleurs ; ils prouvent que les déclencheurs de l'effacement sont les bons de bout en bout.
class RetainedZonesWiringTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockHubMessageSender> mockHubMessageSender;
    ::testing::NiceMock<MockLocalFeedback> mockLocalFeedback;
    ::testing::NiceMock<MockSessionMessageSender> mockSessionMessageSender;
    ::testing::NiceMock<MockScreen> mockScreen;
    TappableZonesScreen tappableZonesScreen{mockScreen, 800, 480};
    ::testing::NiceMock<MockRegionRedrawer> mockRegionRedrawer;
    RetainingScreen retainingScreen{tappableZonesScreen, mockRegionRedrawer};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    VisibleTopBar visibleTopBar;
    BuzzedState buzzedState;
    LcdRenderer lcdRenderer{retainingScreen, buzzerBehavior, visibleTopBar, buzzedState, retainingScreen, retainingScreen};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockAcceptedTokenListener> mockAcceptedTokenListener;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, mockSessionMessageSender, lcdRenderer, lcdRenderer, lcdRenderer, networkHalt, mockAcceptedTokenListener, mockAuthSuccessListener};

    const TopBar topBar = TopBar::ForAccount("quiz_buzzer_01");
    const std::vector<std::string> fourZones{"un", "deux", "trois", "quatre"};
    const std::string mcqResult = "{\"type\":\"question_result\",\"correct_answer\":\"B\",\"player_answer\":\"C\",\"correct\":false}";

    void SetUp() override
    {
        handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
        handler.OnMessageReceived("{\"type\":\"question_choices\",\"choices\":[\"un\",\"deux\",\"trois\",\"quatre\"]}");
    }

    ScreenModel ResultOverTheZones() const
    {
        return MarkedZonesScreen{ExpectedTexts::McqResultHeader("B", "C"), fourZones, 1, 2, ExpectedTexts::McqResultWithoutZones("B", "C"), false, Palette::PlayerColors[0]};
    }

    ScreenModel ResultWithoutZones() const
    {
        return TextScreen{ExpectedTexts::McqResultWithoutZones("B", "C")};
    }
};

TEST_F(RetainedZonesWiringTest, TheResultOfTheQuestionShowsItsZonesUnderTheOneLineHeaderWithTheMarkOfThePlayerOnItsAnswer)
{
    EXPECT_CALL(mockScreen, Display(topBar, ResultOverTheZones())).Times(1);

    handler.OnMessageReceived(mcqResult);
}

TEST_F(RetainedZonesWiringTest, TheResultAfterTheAuthSuccessOfAReconnectionShowsNoZoneOfTheQuestionBefore)
{
    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);

    EXPECT_CALL(mockScreen, Display(topBar, ResultWithoutZones())).Times(1);

    handler.OnMessageReceived(mcqResult);
}

TEST_F(RetainedZonesWiringTest, TheResultAfterTheAuthSuccessThatAnswersAnAuthRefreshKeepsTheZones)
{
    ON_CALL(mockAcceptedTokenListener, OnAuthSuccess()).WillByDefault(::testing::Return(true));
    handler.OnMessageReceived(AuthSuccess);

    EXPECT_CALL(mockScreen, Display(topBar, ResultOverTheZones())).Times(1);

    handler.OnMessageReceived(mcqResult);
}

TEST_F(RetainedZonesWiringTest, TheResultAfterTheNextQuestionOpenShowsNoZoneOfTheQuestionBefore)
{
    handler.OnMessageReceived("{\"type\":\"question_open\",\"title\":\"Quel fleuve ?\"}");

    EXPECT_CALL(mockScreen, Display(topBar, ResultWithoutZones())).Times(1);

    handler.OnMessageReceived(mcqResult);
}

// Décision #212 : une `question_choices` manquante après le titre de la question suivante ne laisse pas les propositions d'avant sous son résultat.
TEST_F(RetainedZonesWiringTest, TheResultAfterTheNextQuestionTitleWithoutChoicesShowsNoZoneOfTheQuestionBefore)
{
    handler.OnMessageReceived("{\"type\":\"question_title\",\"question_index\":1,\"title\":\"Quel fleuve ?\"}");

    EXPECT_CALL(mockScreen, Display(topBar, ResultWithoutZones())).Times(1);

    handler.OnMessageReceived(mcqResult);
}

// Les zones tactiles sont inactives sous le repli plein écran comme sous le résultat à zones (US-FW-013 CA-12) : seul un `ZonesScreen` les active.
TEST_F(RetainedZonesWiringTest, TheTouchZonesAreInactiveUnderTheResultWhetherOrNotItHasZones)
{
    ASSERT_FALSE(tappableZonesScreen.Zones().empty());
    handler.OnMessageReceived(mcqResult);
    EXPECT_TRUE(tappableZonesScreen.Zones().empty());

    handler.OnMessageReceived(AuthSuccessOfQuizBuzzer01);
    handler.OnMessageReceived(mcqResult);
    EXPECT_TRUE(tappableZonesScreen.Zones().empty());
}

// Le résultat d'une question de rapidité (US-FW-013 CA-7 à CA-12), de bout en bout : désérialisation réelle, présentateur, retenue et zones tactiles réels, derrière le vrai `ConnectionEventHandler`.
// Nés verts (contrat) : leurs unités sont prouvées ailleurs ; ils prouvent que le gain du hub arrive à l'écran et que les zones d'une question d'avant sont inactives.
class SpeedResultWiringTest : public RetainedZonesWiringTest
{
protected:
    static ScreenModel Banner(const std::string &bannerText, SpeedVerdict verdict)
    {
        return SpeedResultScreen{bannerText, "Bonne réponse", "La Loire", verdict};
    }
};

TEST_F(SpeedResultWiringTest, ThePointsEarnedByTheHubReachTheBanner)
{
    EXPECT_CALL(mockScreen, Display(topBar, Banner("Validé · +10 pts", SpeedVerdict::Validated))).Times(1);

    handler.OnMessageReceived("{\"type\":\"question_result\",\"correct_answer\":\"La Loire\",\"correct\":true,\"points_earned\":10,\"cumulative_score\":30}");
}

TEST_F(SpeedResultWiringTest, APointsEarnedThatIsNotAnIntegerStillShowsTheValidatedBanner)
{
    EXPECT_CALL(mockScreen, Display(topBar, Banner("Validé", SpeedVerdict::Validated))).Times(1);

    handler.OnMessageReceived("{\"type\":\"question_result\",\"correct_answer\":\"La Loire\",\"correct\":true,\"points_earned\":\"dix\"}");
}

TEST_F(SpeedResultWiringTest, ANotCorrectResultShowsNoPointsEvenWhenTheHubSendsThem)
{
    EXPECT_CALL(mockScreen, Display(topBar, Banner("Question terminée", SpeedVerdict::Over))).Times(1);

    handler.OnMessageReceived("{\"type\":\"question_result\",\"correct_answer\":\"La Loire\",\"correct\":false,\"points_earned\":10}");
}

TEST_F(SpeedResultWiringTest, TheTouchZonesOfTheQuestionBeforeAreInactiveUnderTheResult)
{
    ASSERT_FALSE(tappableZonesScreen.Zones().empty());

    handler.OnMessageReceived("{\"type\":\"question_result\",\"correct_answer\":\"La Loire\",\"correct\":true}");

    EXPECT_TRUE(tappableZonesScreen.Zones().empty());
}

// ---- L'`auth_success` signalé à l'appairage Bluetooth (US-FW-024 CA-2) ----

TEST_F(ConnectionEventHandlerTest, TellsThePairingOfAnAuthSuccessOnceItIsRendered)
{
    ::testing::InSequence sequence;
    EXPECT_CALL(mockMessageRenderer, Apply(::testing::Property(&HubMessage::Type, "auth_success"))).Times(1);
    EXPECT_CALL(mockAuthSuccessListener, OnAuthSuccess()).Times(1);

    handler.OnMessageReceived("{\"type\":\"auth_success\"}");
}

// Seule une ouverture prévient : la réponse à un `auth_refresh` arrive pendant la partie (US-FW-007 CA-6).
TEST_F(ConnectionEventHandlerTest, TellsThePairingNothingForTheAuthSuccessAnsweringAnAuthRefresh)
{
    ON_CALL(mockAcceptedTokenListener, OnAuthSuccess()).WillByDefault(::testing::Return(true));
    EXPECT_CALL(mockAuthSuccessListener, OnAuthSuccess()).Times(0);

    handler.OnMessageReceived(AuthSuccess);
}

TEST_F(ConnectionEventHandlerTest, TellsThePairingNothingForAnotherMessage)
{
    EXPECT_CALL(mockAuthSuccessListener, OnAuthSuccess()).Times(0);

    handler.OnMessageReceived("{\"type\":\"token_expiring_soon\"}");
}

// ---- Le jeton accepté de bout en bout : le vrai sender, le vrai gestionnaire et le vrai suivi (US-FW-021 CA-12, constat 11) ----

class AcceptedTokenFlowTest : public ::testing::Test
{
protected:
    ::testing::NiceMock<MockMessageRenderer> mockMessageRenderer;
    MockHubMessageSender mockHubMessageSender;
    MockLocalFeedback mockLocalFeedback;
    ::testing::NiceMock<MockPayloadSocketWriter> mockPayloadSocketWriter;
    FakeAsyncLogin login;
    FakeClock clock;
    ::testing::NiceMock<MockLoginRefusalListener> mockLoginRefusalListener;
    AcceptedTokenTracker tracker;
    TokenSessionMessageSender sender{mockPayloadSocketWriter, MessageSerializer{}, login, clock, 5000, mockLoginRefusalListener, tracker};
    BuzzerBehavior buzzerBehavior{mockHubMessageSender, mockLocalFeedback};
    HubMessageDispatcher dispatcher{buzzerBehavior};
    ReconnectionPolicy policy;
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    ::testing::NiceMock<MockOutOfGameDisplay> mockOutOfGameDisplay;
    ::testing::NiceMock<MockLinkStateDisplay> mockLinkStateDisplay;
    ::testing::NiceMock<MockAuthSuccessListener> mockAuthSuccessListener;
    ConnectionEventHandler handler{policy, dispatcher, sender, mockMessageRenderer, mockOutOfGameDisplay, mockLinkStateDisplay, networkHalt, tracker, mockAuthSuccessListener};

    // La connexion s'ouvre et l'`auth` part avec ce jeton frais, sans réponse du hub encore.
    void OpenAndSendAuth(const std::string &freshToken)
    {
        handler.OnConnectionEstablished();
        login.Finish(LoginResult{LoginStatus::Success, freshToken});
        handler.PollSession();
    }

    void HubAnswersAuthSuccess()
    {
        handler.OnMessageReceived("{\"type\":\"auth_success\"}");
    }

    // Le hub annonce l'échéance et l'`auth_refresh` part avec ce jeton frais.
    void RenewWith(const std::string &freshToken)
    {
        handler.OnMessageReceived("{\"type\":\"token_expiring_soon\"}");
        login.Finish(LoginResult{LoginStatus::Success, freshToken});
        handler.PollSession();
    }
};

TEST_F(AcceptedTokenFlowTest, HasNoCurrentTokenBeforeTheFirstAuthSuccess)
{
    OpenAndSendAuth("opening-token");

    EXPECT_EQ(tracker.CurrentToken(), "");
}

TEST_F(AcceptedTokenFlowTest, TheTokenOfTheAuthIsCurrentOnceTheHubAnsweredAuthSuccess)
{
    OpenAndSendAuth("opening-token");

    HubAnswersAuthSuccess();

    EXPECT_EQ(tracker.CurrentToken(), "opening-token");
}

TEST_F(AcceptedTokenFlowTest, TheTokenOfTheAuthIsTheLastKnownOneWhenTheLoginFailed)
{
    sender.UpdateToken("startup-token");
    handler.OnConnectionEstablished();
    login.Finish(LoginResult{LoginStatus::Failed, ""});
    handler.PollSession();

    HubAnswersAuthSuccess();

    EXPECT_EQ(tracker.CurrentToken(), "startup-token");
}

TEST_F(AcceptedTokenFlowTest, TheTokenOfTheAuthRefreshIsCurrentOnceTheHubAnsweredAuthSuccess)
{
    OpenAndSendAuth("opening-token");
    HubAnswersAuthSuccess();
    RenewWith("renewed-token");
    EXPECT_EQ(tracker.CurrentToken(), "opening-token");

    HubAnswersAuthSuccess();

    EXPECT_EQ(tracker.CurrentToken(), "renewed-token");
}

// L'ordre des réponses vient du seul suivi (US-FW-007 CA-6) : de bout en bout, l'`auth_success` d'une ouverture est rendu, celui d'un `auth_refresh` ne l'est pas.
TEST_F(AcceptedTokenFlowTest, TheAuthSuccessAnsweringTheAuthIsRendered)
{
    OpenAndSendAuth("opening-token");

    EXPECT_CALL(mockMessageRenderer, Apply(AnAuthSuccess())).Times(1);

    HubAnswersAuthSuccess();
}

TEST_F(AcceptedTokenFlowTest, TheAuthSuccessAnsweringAnAuthRefreshIsNotRendered)
{
    OpenAndSendAuth("opening-token");
    HubAnswersAuthSuccess();
    RenewWith("renewed-token");

    EXPECT_CALL(mockMessageRenderer, Apply(AnAuthSuccess())).Times(0);

    HubAnswersAuthSuccess();
}

TEST_F(AcceptedTokenFlowTest, TheAuthSuccessAnsweringTheAuthIsRenderedEvenWhenAnAuthRefreshLeftBeforeIt)
{
    OpenAndSendAuth("opening-token");
    RenewWith("renewed-token");

    EXPECT_CALL(mockMessageRenderer, Apply(AnAuthSuccess())).Times(1);

    HubAnswersAuthSuccess();
    HubAnswersAuthSuccess();
}

TEST_F(AcceptedTokenFlowTest, TheAuthSuccessOfAnOpeningIsRenderedAfterARenewalThatWasAnswered)
{
    OpenAndSendAuth("opening-token");
    HubAnswersAuthSuccess();
    RenewWith("renewed-token");
    HubAnswersAuthSuccess();
    handler.OnConnectionLost();
    handler.OnConnectionEstablished();
    login.Finish(LoginResult{LoginStatus::Success, "reopening-token"});
    handler.PollSession();

    EXPECT_CALL(mockMessageRenderer, Apply(AnAuthSuccess())).Times(1);

    HubAnswersAuthSuccess();
}

TEST_F(AcceptedTokenFlowTest, EveryAuthSuccessAnsweringTheAuthRefreshesOfABurstIsSilentAndTheNextOneIsRendered)
{
    OpenAndSendAuth("opening-token");
    HubAnswersAuthSuccess();
    RenewWith("first-renewed-token");
    RenewWith("second-renewed-token");

    EXPECT_CALL(mockMessageRenderer, Apply(AnAuthSuccess())).Times(1);

    HubAnswersAuthSuccess();
    HubAnswersAuthSuccess();
    HubAnswersAuthSuccess();
}

TEST_F(AcceptedTokenFlowTest, AnAuthRefreshLeftUnansweredDoesNotSilenceTheAuthSuccessOfTheNextConnection)
{
    OpenAndSendAuth("opening-token");
    HubAnswersAuthSuccess();
    RenewWith("renewed-token");
    handler.OnConnectionLost();
    handler.OnConnectionEstablished();
    login.Finish(LoginResult{LoginStatus::Success, "reopening-token"});
    handler.PollSession();

    EXPECT_CALL(mockMessageRenderer, Apply(AnAuthSuccess())).Times(1);

    HubAnswersAuthSuccess();
}

TEST_F(AcceptedTokenFlowTest, KeepsTheCurrentTokenWhenTheRenewalLoginFailsAndNothingIsSent)
{
    OpenAndSendAuth("opening-token");
    HubAnswersAuthSuccess();
    handler.OnMessageReceived("{\"type\":\"token_expiring_soon\"}");
    login.Finish(LoginResult{LoginStatus::Failed, ""});
    handler.PollSession();

    HubAnswersAuthSuccess();

    EXPECT_EQ(tracker.CurrentToken(), "opening-token");
}

TEST_F(AcceptedTokenFlowTest, AReconnectionEmptiesTheWaitingTokensAndKeepsTheAcceptedOne)
{
    OpenAndSendAuth("opening-token");
    HubAnswersAuthSuccess();
    RenewWith("renewed-token");
    handler.OnConnectionLost();

    handler.OnConnectionEstablished();
    HubAnswersAuthSuccess();

    EXPECT_EQ(tracker.CurrentToken(), "opening-token");
}

// Risque « auth_refresh refusé » (décision #180) : le hub ferme la connexion en 4001 ou 4002 sur un `auth_refresh` refusé (docs/specs/error-codes.md du hub) ;
// le jeton refusé ne devient jamais courant : la reconnexion vide la file, le nouvel `auth` et son `auth_success` donnent le jeton courant.
TEST_F(AcceptedTokenFlowTest, TheTokenOfARefusedAuthRefreshNeverBecomesCurrent)
{
    OpenAndSendAuth("opening-token");
    HubAnswersAuthSuccess();
    RenewWith("refused-refresh-token");
    handler.OnConnectionLost();
    handler.OnConnectionEstablished();
    login.Finish(LoginResult{LoginStatus::Success, "new-auth-token"});
    handler.PollSession();
    EXPECT_EQ(tracker.CurrentToken(), "opening-token");

    HubAnswersAuthSuccess();

    EXPECT_EQ(tracker.CurrentToken(), "new-auth-token");
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
