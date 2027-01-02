#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "../mocks/ConnectionMocks.h"
#include "../mocks/ScreenMocks.h"
#include "../mocks/StartupMocks.h"
#include "BuzzerLoop.h"
#include "ButtonPressDetector.h"
#include "ConnectionOpener.h"
#include "InitScreenDisplay.h"
#include "PairingScreenDisplay.h"
#include "LoginOutcomeDisplay.h"
#include "NetworkHalt.h"
#include "NetworkLoop.h"
#include "StartupSequence.h"
#include "TokenAcquisition.h"
#include "TappableZonesScreen.h"
#include "TokenUpdater.h"

using ::testing::Return;

TEST(TokenAcquisitionTest, ReturnsTheTokenWithoutWaitingWhenTheLoginSucceedsImmediately)
{
    MockTokenFetcher mockTokenFetcher;
    MockSleeper mockSleeper;
    ConnectedWifi connectedWifi;
    TokenAcquisition tokenAcquisition{mockTokenFetcher, connectedWifi, mockSleeper, 5000};

    EXPECT_CALL(mockTokenFetcher, Fetch()).WillOnce(Return(LoginResult{LoginStatus::Success, "any-token"}));
    EXPECT_CALL(mockSleeper, Sleep(::testing::_)).Times(0);

    LoginResult result = tokenAcquisition.Acquire();

    EXPECT_EQ(LoginStatus::Success, result.status);
    EXPECT_EQ("any-token", result.token);
}

TEST(TokenAcquisitionTest, WaitsTheRetryDelayThenTriesAgainWhenTheLoginFails)
{
    MockTokenFetcher mockTokenFetcher;
    MockSleeper mockSleeper;
    ConnectedWifi connectedWifi;
    TokenAcquisition tokenAcquisition{mockTokenFetcher, connectedWifi, mockSleeper, 1234};

    ::testing::InSequence sequence;
    EXPECT_CALL(mockTokenFetcher, Fetch()).WillOnce(Return(LoginResult{LoginStatus::Failed, ""}));
    EXPECT_CALL(mockSleeper, Sleep(1234)).Times(1);
    EXPECT_CALL(mockTokenFetcher, Fetch()).WillOnce(Return(LoginResult{LoginStatus::Success, "any-token"}));

    LoginResult result = tokenAcquisition.Acquire();

    EXPECT_EQ(LoginStatus::Success, result.status);
    EXPECT_EQ("any-token", result.token);
}

TEST(TokenAcquisitionTest, KeepsTryingAsLongAsTheLoginFails)
{
    MockTokenFetcher mockTokenFetcher;
    MockSleeper mockSleeper;
    ConnectedWifi connectedWifi;
    TokenAcquisition tokenAcquisition{mockTokenFetcher, connectedWifi, mockSleeper, 5000};

    EXPECT_CALL(mockTokenFetcher, Fetch())
        .WillOnce(Return(LoginResult{LoginStatus::Failed, ""}))
        .WillOnce(Return(LoginResult{LoginStatus::Failed, ""}))
        .WillOnce(Return(LoginResult{LoginStatus::Failed, ""}))
        .WillOnce(Return(LoginResult{LoginStatus::Success, "any-token"}));
    EXPECT_CALL(mockSleeper, Sleep(5000)).Times(3);

    LoginResult result = tokenAcquisition.Acquire();

    EXPECT_EQ("any-token", result.token);
}

// US-FW-005 : le Wi-Fi est attendu avant chaque essai, pas seulement avant le premier.
TEST(TokenAcquisitionTest, WaitsForTheWifiBeforeEachAttempt)
{
    MockTokenFetcher mockTokenFetcher;
    MockWifiWaiter mockWifiWaiter;
    MockSleeper mockSleeper;
    TokenAcquisition tokenAcquisition{mockTokenFetcher, mockWifiWaiter, mockSleeper, 5000};

    ::testing::InSequence sequence;
    EXPECT_CALL(mockWifiWaiter, WaitUntilConnected()).Times(1);
    EXPECT_CALL(mockTokenFetcher, Fetch()).WillOnce(Return(LoginResult{LoginStatus::Failed, ""}));
    EXPECT_CALL(mockSleeper, Sleep(5000)).Times(1);
    EXPECT_CALL(mockWifiWaiter, WaitUntilConnected()).Times(1);
    EXPECT_CALL(mockTokenFetcher, Fetch()).WillOnce(Return(LoginResult{LoginStatus::Success, "any-token"}));

    LoginResult result = tokenAcquisition.Acquire();

    EXPECT_EQ("any-token", result.token);
}

TEST(TokenAcquisitionTest, StopsAtOnceWhenTheCredentialsAreRefused)
{
    MockTokenFetcher mockTokenFetcher;
    MockSleeper mockSleeper;
    ConnectedWifi connectedWifi;
    TokenAcquisition tokenAcquisition{mockTokenFetcher, connectedWifi, mockSleeper, 5000};

    EXPECT_CALL(mockTokenFetcher, Fetch()).Times(1).WillOnce(Return(LoginResult{LoginStatus::InvalidCredentials, ""}));
    EXPECT_CALL(mockSleeper, Sleep(::testing::_)).Times(0);

    LoginResult result = tokenAcquisition.Acquire();

    EXPECT_EQ(LoginStatus::InvalidCredentials, result.status);
    EXPECT_EQ("", result.token);
}

TEST(TokenAcquisitionTest, StopsWhenTheCredentialsAreRefusedAfterAFailure)
{
    MockTokenFetcher mockTokenFetcher;
    MockSleeper mockSleeper;
    ConnectedWifi connectedWifi;
    TokenAcquisition tokenAcquisition{mockTokenFetcher, connectedWifi, mockSleeper, 5000};

    EXPECT_CALL(mockTokenFetcher, Fetch())
        .WillOnce(Return(LoginResult{LoginStatus::Failed, ""}))
        .WillOnce(Return(LoginResult{LoginStatus::InvalidCredentials, ""}));
    EXPECT_CALL(mockSleeper, Sleep(5000)).Times(1);

    LoginResult result = tokenAcquisition.Acquire();

    EXPECT_EQ(LoginStatus::InvalidCredentials, result.status);
}

// Le repli `WillRepeatedly` borne la boucle si le code réessayait à tort : le test échoue (le `Sleep` d'une relance est refusé) au lieu de boucler sans fin.
TEST(TokenAcquisitionTest, StopsAtOnceWhenTheLoginIsRejected)
{
    MockTokenFetcher mockTokenFetcher;
    MockSleeper mockSleeper;
    ConnectedWifi connectedWifi;
    TokenAcquisition tokenAcquisition{mockTokenFetcher, connectedWifi, mockSleeper, 5000};

    EXPECT_CALL(mockTokenFetcher, Fetch())
        .WillOnce(Return(LoginResult{LoginStatus::Rejected, ""}))
        .WillRepeatedly(Return(LoginResult{LoginStatus::InvalidCredentials, ""}));
    EXPECT_CALL(mockSleeper, Sleep(::testing::_)).Times(0);

    LoginResult result = tokenAcquisition.Acquire();

    EXPECT_EQ(LoginStatus::Rejected, result.status);
    EXPECT_EQ("", result.token);
}

TEST(TokenAcquisitionTest, StopsWhenTheLoginIsRejectedAfterAFailure)
{
    MockTokenFetcher mockTokenFetcher;
    MockSleeper mockSleeper;
    ConnectedWifi connectedWifi;
    TokenAcquisition tokenAcquisition{mockTokenFetcher, connectedWifi, mockSleeper, 5000};

    EXPECT_CALL(mockTokenFetcher, Fetch())
        .WillOnce(Return(LoginResult{LoginStatus::Failed, ""}))
        .WillOnce(Return(LoginResult{LoginStatus::Rejected, ""}))
        .WillRepeatedly(Return(LoginResult{LoginStatus::InvalidCredentials, ""}));
    EXPECT_CALL(mockSleeper, Sleep(5000)).Times(1);

    LoginResult result = tokenAcquisition.Acquire();

    EXPECT_EQ(LoginStatus::Rejected, result.status);
}

TEST(TokenAcquisitionTest, TreatsASuccessWithoutTokenAsAFailure)
{
    MockTokenFetcher mockTokenFetcher;
    MockSleeper mockSleeper;
    ConnectedWifi connectedWifi;
    TokenAcquisition tokenAcquisition{mockTokenFetcher, connectedWifi, mockSleeper, 5000};

    EXPECT_CALL(mockTokenFetcher, Fetch())
        .WillOnce(Return(LoginResult{LoginStatus::Success, ""}))
        .WillOnce(Return(LoginResult{LoginStatus::Success, "any-token"}));
    EXPECT_CALL(mockSleeper, Sleep(5000)).Times(1);

    LoginResult result = tokenAcquisition.Acquire();

    EXPECT_EQ("any-token", result.token);
}

TEST(InitScreenDisplayTest, ShowsTheLogoAndTheConnectionLabelUnderAnEmptyTopBarWithTheLinkCut)
{
    MockScreen mockScreen;
    InitScreenDisplay initScreenDisplay{mockScreen};

    EXPECT_CALL(mockScreen, Display(TopBar::ForPlayer("").WithLinkCut(), ScreenModel{TextScreen{"Buzz’\nO’Live\nConnexion…"}})).Times(1);

    initScreenDisplay.Show();
}

TEST(InitScreenDisplayTest, HidesTheTappableZonesWhenItGoesThroughTheTappableZonesScreen)
{
    MockScreen mockScreen;
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(::testing::AnyNumber());
    TappableZonesScreen tappableZonesScreen{mockScreen, 800, 480};
    InitScreenDisplay initScreenDisplay{tappableZonesScreen};
    tappableZonesScreen.Display(TopBar::ForPlayer(""), ZonesScreen{{"A", "B", "C", "D"}});
    ASSERT_FALSE(tappableZonesScreen.Zones().empty());

    initScreenDisplay.Show();

    EXPECT_TRUE(tappableZonesScreen.Zones().empty());
}

// US-FW-024 CA-8 : l'écran d'appairage sous le bandeau de l'init (nom vide, liaison coupée) ; le nom du buzzer est lu à l'affichage, `setup()` le remplit après la construction.
TEST(PairingScreenDisplayTest, ShowsTheBuzzerNameUnderAnEmptyTopBarWithTheLinkCut)
{
    MockScreen mockScreen;
    std::string buzzerName;
    PairingScreenDisplay pairingScreenDisplay{mockScreen, buzzerName};
    buzzerName = "BuzzOLive-7A3F";

    EXPECT_CALL(mockScreen, Display(TopBar::ForPlayer("").WithLinkCut(), ScreenModel{PairingScreen{"Appairage", "BuzzOLive-7A3F", "Dans Buzz’O’Live sur le PC : Buzzers > Ajouter"}})).Times(1);

    pairingScreenDisplay.Show();
}

// US-FW-024 CA-8 : à travers `TappableZonesScreen`, l'écran d'appairage désactive les quatre zones tactiles, comme l'init et l'écran de refus.
TEST(PairingScreenDisplayTest, HidesTheTappableZonesWhenItGoesThroughTheTappableZonesScreen)
{
    MockScreen mockScreen;
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(::testing::AnyNumber());
    TappableZonesScreen tappableZonesScreen{mockScreen, 800, 480};
    const std::string buzzerName = "BuzzOLive-7A3F";
    PairingScreenDisplay pairingScreenDisplay{tappableZonesScreen, buzzerName};
    tappableZonesScreen.Display(TopBar::ForPlayer(""), ZonesScreen{{"A", "B", "C", "D"}});
    ASSERT_EQ(4u, tappableZonesScreen.Zones().size());

    pairingScreenDisplay.Show();

    EXPECT_TRUE(tappableZonesScreen.Zones().empty());
}

TEST(LoginOutcomeDisplayTest, ShowsTheRefusalScreenUnderTheInitTopBarWhenTheCredentialsAreRefused)
{
    MockScreen mockScreen;
    LoginOutcomeDisplay loginOutcomeDisplay{mockScreen};

    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{ScreenPresenter{}.ScreenForLoginRefused()})).Times(1);

    loginOutcomeDisplay.Show(LoginResult{LoginStatus::InvalidCredentials, ""});
}

TEST(LoginOutcomeDisplayTest, ShowsTheSameRefusalScreenWhenTheLoginIsRejected)
{
    MockScreen mockScreen;
    LoginOutcomeDisplay loginOutcomeDisplay{mockScreen};

    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{ScreenPresenter{}.ScreenForLoginRefused()})).Times(1);

    loginOutcomeDisplay.Show(LoginResult{LoginStatus::Rejected, ""});
}

class LoginOutcomeWithoutRefusalTest : public ::testing::TestWithParam<LoginResult>
{
};

TEST_P(LoginOutcomeWithoutRefusalTest, LeavesTheScreenUntouched)
{
    MockScreen mockScreen;
    LoginOutcomeDisplay loginOutcomeDisplay{mockScreen};

    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);

    loginOutcomeDisplay.Show(GetParam());
}

INSTANTIATE_TEST_SUITE_P(
    OutcomesThatAreNotARefusal,
    LoginOutcomeWithoutRefusalTest,
    ::testing::Values(LoginResult{LoginStatus::Success, "any-token"}, LoginResult{LoginStatus::Failed, ""}));

class MockTokenUpdater : public TokenUpdater
{
public:
    MOCK_METHOD(void, UpdateToken, (const std::string &), (override));
};

class MockConnectionOpener : public ConnectionOpener
{
public:
    MOCK_METHOD(void, SetReconnectInterval, (unsigned long), (override));
    MOCK_METHOD(void, SetHeartbeat, (const HeartbeatSettings &), (override));
    MOCK_METHOD(void, Open, (), (override));
};

MATCHER_P(IsTheHeartbeat, expected, "")
{
    return arg.pingIntervalMilliseconds == expected.pingIntervalMilliseconds && arg.pongTimeoutMilliseconds == expected.pongTimeoutMilliseconds &&
           arg.missedPongsBeforeDisconnect == expected.missedPongsBeforeDisconnect;
}

class MockNetworkLoop : public NetworkLoop
{
public:
    MOCK_METHOD(void, Loop, (), (override));
};

class MockButtonReader : public ButtonReader
{
public:
    MOCK_METHOD(ButtonInput, DeduceButton, (), (override));
};

class MockButtonPressTranslator : public ButtonPressTranslator
{
public:
    MOCK_METHOD(void, TranslateButtonPress, (ButtonInput), (override));
};

// La séquence de démarrage et la boucle câblées comme dans `main.cpp` : mêmes objets, mêmes ports, dont les lecteurs d'appui.
class StartupAndLoopTest : public ::testing::Test
{
protected:
    static constexpr unsigned long RetryDelayMilliseconds = 5000;
    static constexpr unsigned long ReconnectIntervalMilliseconds = 4321;

    MockTokenFetcher mockTokenFetcher;
    MockSleeper mockSleeper;
    ConnectedWifi connectedWifi;
    TokenAcquisition tokenAcquisition{mockTokenFetcher, connectedWifi, mockSleeper, RetryDelayMilliseconds};
    MockScreen mockScreen;
    LoginOutcomeDisplay loginOutcomeDisplay{mockScreen};
    MockTokenUpdater mockTokenUpdater;
    MockConnectionOpener mockConnectionOpener;
    StartupSequence startupSequence{tokenAcquisition, loginOutcomeDisplay, mockTokenUpdater, mockConnectionOpener, ReconnectIntervalMilliseconds};

    MockConnectionCloser mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    MockNetworkLoop mockNetworkLoop;
    MockButtonReader mockPhysicalButtonReader;
    MockButtonReader mockTouchButtonReader;
    MockButtonPressTranslator mockButtonPressTranslator;
    ButtonPressDetector buttonPressDetector{mockPhysicalButtonReader, mockButtonPressTranslator};
    ButtonPressDetector touchPressDetector{mockTouchButtonReader, mockButtonPressTranslator};
    MockClock mockClock;
    MockScreenAnimator mockScreenAnimator;
    ::testing::NiceMock<MockPairingPoller> mockPairingPoller;
    BuzzerLoop buzzerLoop{mockPairingPoller, startupSequence, networkHalt, mockNetworkLoop, buttonPressDetector, touchPressDetector, mockClock, mockScreenAnimator};

    void ExpectNothingIsReadOrPolled()
    {
        EXPECT_CALL(mockNetworkLoop, Loop()).Times(0);
        EXPECT_CALL(mockPhysicalButtonReader, DeduceButton()).Times(0);
        EXPECT_CALL(mockTouchButtonReader, DeduceButton()).Times(0);
        EXPECT_CALL(mockClock, NowMilliseconds()).Times(0);
        EXPECT_CALL(mockScreenAnimator, Animate(::testing::_)).Times(0);
    }

    void ExpectTheWebSocketIsNotOpened()
    {
        EXPECT_CALL(mockTokenUpdater, UpdateToken(::testing::_)).Times(0);
        EXPECT_CALL(mockConnectionOpener, SetReconnectInterval(::testing::_)).Times(0);
        EXPECT_CALL(mockConnectionOpener, SetHeartbeat(::testing::_)).Times(0);
        EXPECT_CALL(mockConnectionOpener, Open()).Times(0);
    }

    void ExpectTheRefusalScreen()
    {
        EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{ScreenPresenter{}.ScreenForLoginRefused()})).Times(1);
    }
};

TEST_F(StartupAndLoopTest, OpensTheWebSocketWithTheTokenOnceTheLoginSucceeds)
{
    EXPECT_CALL(mockTokenFetcher, Fetch()).WillOnce(Return(LoginResult{LoginStatus::Success, "any-token"}));
    EXPECT_CALL(mockSleeper, Sleep(::testing::_)).Times(0);
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(0);
    ::testing::InSequence sequence;
    EXPECT_CALL(mockTokenUpdater, UpdateToken("any-token")).Times(1);
    EXPECT_CALL(mockConnectionOpener, SetReconnectInterval(ReconnectIntervalMilliseconds)).Times(1);
    EXPECT_CALL(mockConnectionOpener, Open()).Times(1);

    StartupOutcome outcome = startupSequence.Run();

    EXPECT_EQ(StartupOutcome::Started, outcome);
    EXPECT_FALSE(startupSequence.IsHalted());
}

// US-FW-006 CA-12 : les valeurs de production, écrites en clair (un ping toutes les 15 s, un pong sous 3 s, coupure au 2e oubli : un hub muet est coupé environ 21 s après).
// Le ping est réglé avant l'ouverture, comme l'intervalle de reconnexion, pour que la première connexion le porte déjà.
TEST_F(StartupAndLoopTest, SetsTheProductionHeartbeatBeforeOpeningTheWebSocket)
{
    EXPECT_CALL(mockTokenFetcher, Fetch()).WillOnce(Return(LoginResult{LoginStatus::Success, "any-token"}));
    ::testing::InSequence sequence;
    EXPECT_CALL(mockConnectionOpener, SetHeartbeat(IsTheHeartbeat(HeartbeatSettings{15000, 3000, 2}))).Times(1);
    EXPECT_CALL(mockConnectionOpener, Open()).Times(1);

    startupSequence.Run();
}

TEST_F(StartupAndLoopTest, OpensTheWebSocketWithTheTokenOfTheLoginThatSucceedsAfterFailures)
{
    EXPECT_CALL(mockTokenFetcher, Fetch())
        .WillOnce(Return(LoginResult{LoginStatus::Failed, ""}))
        .WillOnce(Return(LoginResult{LoginStatus::Success, "second-token"}));
    EXPECT_CALL(mockSleeper, Sleep(RetryDelayMilliseconds)).Times(1);
    EXPECT_CALL(mockTokenUpdater, UpdateToken("second-token")).Times(1);
    EXPECT_CALL(mockConnectionOpener, SetReconnectInterval(ReconnectIntervalMilliseconds)).Times(1);
    EXPECT_CALL(mockConnectionOpener, Open()).Times(1);

    EXPECT_EQ(StartupOutcome::Started, startupSequence.Run());
}

TEST_F(StartupAndLoopTest, IsNotHaltedBeforeItRuns)
{
    EXPECT_FALSE(startupSequence.IsHalted());
}

TEST_F(StartupAndLoopTest, ShowsTheRefusalAndDoesNotOpenTheWebSocketWhenTheCredentialsAreRefusedAtOnce)
{
    EXPECT_CALL(mockTokenFetcher, Fetch()).Times(1).WillOnce(Return(LoginResult{LoginStatus::InvalidCredentials, ""}));
    EXPECT_CALL(mockSleeper, Sleep(::testing::_)).Times(0);
    ExpectTheRefusalScreen();
    ExpectTheWebSocketIsNotOpened();

    StartupOutcome outcome = startupSequence.Run();

    EXPECT_EQ(StartupOutcome::Halted, outcome);
    EXPECT_TRUE(startupSequence.IsHalted());
}

TEST_F(StartupAndLoopTest, ShowsTheRefusalAndDoesNotOpenTheWebSocketWhenTheCredentialsAreRefusedAfterFailures)
{
    EXPECT_CALL(mockTokenFetcher, Fetch())
        .Times(3)
        .WillOnce(Return(LoginResult{LoginStatus::Failed, ""}))
        .WillOnce(Return(LoginResult{LoginStatus::Failed, ""}))
        .WillOnce(Return(LoginResult{LoginStatus::InvalidCredentials, ""}));
    EXPECT_CALL(mockSleeper, Sleep(RetryDelayMilliseconds)).Times(2);
    ExpectTheRefusalScreen();
    ExpectTheWebSocketIsNotOpened();

    EXPECT_EQ(StartupOutcome::Halted, startupSequence.Run());
    EXPECT_TRUE(startupSequence.IsHalted());
}

TEST_F(StartupAndLoopTest, ShowsTheRefusalAndDoesNotOpenTheWebSocketWhenTheLoginIsRejectedAtOnce)
{
    EXPECT_CALL(mockTokenFetcher, Fetch())
        .WillOnce(Return(LoginResult{LoginStatus::Rejected, ""}))
        .WillRepeatedly(Return(LoginResult{LoginStatus::InvalidCredentials, ""}));
    EXPECT_CALL(mockSleeper, Sleep(::testing::_)).Times(0);
    ExpectTheRefusalScreen();
    ExpectTheWebSocketIsNotOpened();

    StartupOutcome outcome = startupSequence.Run();

    EXPECT_EQ(StartupOutcome::Halted, outcome);
    EXPECT_TRUE(startupSequence.IsHalted());
}

TEST_F(StartupAndLoopTest, ShowsTheRefusalAndDoesNotOpenTheWebSocketWhenTheLoginIsRejectedAfterFailures)
{
    EXPECT_CALL(mockTokenFetcher, Fetch())
        .WillOnce(Return(LoginResult{LoginStatus::Failed, ""}))
        .WillOnce(Return(LoginResult{LoginStatus::Failed, ""}))
        .WillOnce(Return(LoginResult{LoginStatus::Rejected, ""}))
        .WillRepeatedly(Return(LoginResult{LoginStatus::InvalidCredentials, ""}));
    EXPECT_CALL(mockSleeper, Sleep(RetryDelayMilliseconds)).Times(2);
    ExpectTheRefusalScreen();
    ExpectTheWebSocketIsNotOpened();

    EXPECT_EQ(StartupOutcome::Halted, startupSequence.Run());
    EXPECT_TRUE(startupSequence.IsHalted());
}

TEST_F(StartupAndLoopTest, ReadsNoPressAndPollsNoNetworkWhileTheStartupRunsAndTheLoginSucceeds)
{
    ExpectNothingIsReadOrPolled();
    EXPECT_CALL(mockTokenFetcher, Fetch())
        .WillOnce(Return(LoginResult{LoginStatus::Failed, ""}))
        .WillOnce(Return(LoginResult{LoginStatus::Success, "any-token"}));
    EXPECT_CALL(mockSleeper, Sleep(::testing::_)).Times(1);
    EXPECT_CALL(mockTokenUpdater, UpdateToken(::testing::_)).Times(1);
    EXPECT_CALL(mockConnectionOpener, SetReconnectInterval(::testing::_)).Times(1);
    EXPECT_CALL(mockConnectionOpener, Open()).Times(1);

    startupSequence.Run();
}

TEST_F(StartupAndLoopTest, ReadsNoPressAndPollsNoNetworkWhileTheStartupRunsAndTheLoginIsRefused)
{
    ExpectNothingIsReadOrPolled();
    EXPECT_CALL(mockTokenFetcher, Fetch()).WillOnce(Return(LoginResult{LoginStatus::InvalidCredentials, ""}));
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(1);

    startupSequence.Run();
}

TEST_F(StartupAndLoopTest, TheLoopPollsTheNetworkThenThePhysicalButtonThenTheTouchWhenNothingIsHalted)
{
    EXPECT_CALL(mockTokenFetcher, Fetch()).WillOnce(Return(LoginResult{LoginStatus::Success, "any-token"}));
    EXPECT_CALL(mockTokenUpdater, UpdateToken(::testing::_));
    EXPECT_CALL(mockConnectionOpener, SetReconnectInterval(::testing::_));
    EXPECT_CALL(mockConnectionOpener, Open());
    startupSequence.Run();

    ::testing::InSequence sequence;
    EXPECT_CALL(mockNetworkLoop, Loop()).Times(1);
    EXPECT_CALL(mockPhysicalButtonReader, DeduceButton()).WillOnce(Return(ButtonInput::Unknown));
    EXPECT_CALL(mockTouchButtonReader, DeduceButton()).WillOnce(Return(ButtonInput::Unknown));

    buzzerLoop.Tick();
}

// US-FW-016 CA-1, CA-2 : l'heure est lue une seule fois par tour, au début, et donnée à l'animateur après le réseau et les deux lectures d'appui.
TEST_F(StartupAndLoopTest, TheLoopReadsTheTimeOnceAndGivesItToTheAnimatorAfterThePolls)
{
    ::testing::InSequence sequence;
    EXPECT_CALL(mockClock, NowMilliseconds()).WillOnce(Return(1234ul));
    EXPECT_CALL(mockNetworkLoop, Loop()).Times(1);
    EXPECT_CALL(mockPhysicalButtonReader, DeduceButton()).WillOnce(Return(ButtonInput::Unknown));
    EXPECT_CALL(mockTouchButtonReader, DeduceButton()).WillOnce(Return(ButtonInput::Unknown));
    EXPECT_CALL(mockScreenAnimator, Animate(1234ul)).Times(1);

    buzzerLoop.Tick();
}

// US-FW-016 CA-6 : un réseau arrêté pendant le tour (`401` en reconnexion, dont l'écran de refus vient d'être dessiné) n'est plus animé, dès ce tour.
TEST_F(StartupAndLoopTest, TheLoopDoesNotAnimateTheScreenOnceTheNetworkIsHaltedDuringTheTurn)
{
    EXPECT_CALL(mockClock, NowMilliseconds()).WillOnce(Return(1234ul));
    EXPECT_CALL(mockConnectionCloser, Close()).Times(1);
    EXPECT_CALL(mockNetworkLoop, Loop()).WillOnce([this] { networkHalt.Halt(); });
    EXPECT_CALL(mockScreenAnimator, Animate(::testing::_)).Times(0);

    buzzerLoop.Tick();
}

TEST_F(StartupAndLoopTest, ThePressOfEachReaderReachesTheTranslatorWhenNothingIsHalted)
{
    EXPECT_CALL(mockNetworkLoop, Loop()).Times(1);
    EXPECT_CALL(mockPhysicalButtonReader, DeduceButton()).WillOnce(Return(ButtonInput::Buzz));
    EXPECT_CALL(mockTouchButtonReader, DeduceButton()).WillOnce(Return(ButtonInput::A));
    EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::Buzz)).Times(1);
    EXPECT_CALL(mockButtonPressTranslator, TranslateButtonPress(ButtonInput::A)).Times(1);

    buzzerLoop.Tick();
}

TEST_F(StartupAndLoopTest, TheLoopDoesNothingOnceTheNetworkIsHalted)
{
    EXPECT_CALL(mockConnectionCloser, Close()).Times(1);
    networkHalt.Halt();
    ExpectNothingIsReadOrPolled();

    buzzerLoop.Tick();
    buzzerLoop.Tick();
}

// US-FW-024 CA-11 : une écriture Bluetooth est servie avant le tour du jeu.
TEST_F(StartupAndLoopTest, TheLoopServesThePairingBeforeTheNetwork)
{
    ::testing::InSequence sequence;
    EXPECT_CALL(mockPairingPoller, Poll()).Times(1);
    EXPECT_CALL(mockNetworkLoop, Loop()).Times(1);

    buzzerLoop.Tick();
}

// US-FW-024 CA-2, CA-11 : arrêté par un `401` en reconnexion, le buzzer se reconfigure encore.
TEST_F(StartupAndLoopTest, TheLoopStillServesThePairingOnceTheNetworkIsHalted)
{
    EXPECT_CALL(mockConnectionCloser, Close()).Times(1);
    networkHalt.Halt();
    EXPECT_CALL(mockPairingPoller, Poll()).Times(2);

    buzzerLoop.Tick();
    buzzerLoop.Tick();
}

// US-FW-024 CA-2, CA-11 : arrêté par un `401` ou un `400` au login de `setup()`, aussi.
TEST_F(StartupAndLoopTest, TheLoopStillServesThePairingOnceTheStartupLoginIsRefused)
{
    EXPECT_CALL(mockTokenFetcher, Fetch()).WillOnce(Return(LoginResult{LoginStatus::Rejected, ""}));
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(1);
    startupSequence.Run();
    EXPECT_CALL(mockPairingPoller, Poll()).Times(1);

    buzzerLoop.Tick();
}

class LoopAfterARefusedLoginTest : public StartupAndLoopTest, public ::testing::WithParamInterface<bool>
{
};

TEST_P(LoopAfterARefusedLoginTest, DoesNothingWhetherOrNotTheNetworkIsHalted)
{
    EXPECT_CALL(mockTokenFetcher, Fetch()).WillOnce(Return(LoginResult{LoginStatus::InvalidCredentials, ""}));
    EXPECT_CALL(mockScreen, Display(::testing::_, ::testing::_)).Times(1);
    startupSequence.Run();
    bool networkIsHalted = GetParam();
    EXPECT_CALL(mockConnectionCloser, Close()).Times(networkIsHalted ? 1 : 0);
    if (networkIsHalted)
        networkHalt.Halt();
    ASSERT_EQ(networkIsHalted, networkHalt.IsHalted());
    ExpectNothingIsReadOrPolled();

    buzzerLoop.Tick();
    buzzerLoop.Tick();
    buzzerLoop.Tick();
}

INSTANTIATE_TEST_SUITE_P(
    NetworkHaltedOrNot,
    LoopAfterARefusedLoginTest,
    ::testing::Values(false, true));

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
