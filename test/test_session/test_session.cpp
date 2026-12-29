#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <climits>
#include "../mocks/ConnectionMocks.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/ScreenMocks.h"
#include "../mocks/SessionMocks.h"
#include "../mocks/StartupMocks.h"
#include "TokenSessionMessageSender.h"
#include "LoginRefusalHalt.h"
#include "MessageSerializer.h"
#include "SessionPollingNetworkLoop.h"
#include "AcceptedTokenTracker.h"

using ::testing::StrictMock;

constexpr unsigned long LoginTimeoutMilliseconds = 5000;

static LoginResult AFreshToken(const std::string &token)
{
    return LoginResult{LoginStatus::Success, token};
}

static const LoginResult ALoginThatFailed{LoginStatus::Failed, ""};
static const LoginResult ALoginWithoutToken{LoginStatus::Success, ""};
static const LoginResult ARefusedLogin{LoginStatus::InvalidCredentials, ""};
static const LoginResult ARejectedLogin{LoginStatus::Rejected, ""};

static std::string AuthWith(const std::string &token)
{
    return "{\"type\":\"auth\",\"token\":\"" + token + "\"}";
}

static std::string AuthRefreshWith(const std::string &token)
{
    return "{\"type\":\"auth_refresh\",\"token\":\"" + token + "\"}";
}

class TokenSessionMessageSenderTest : public ::testing::Test
{
protected:
    StrictMock<MockPayloadSocketWriter> mockPayloadSocketWriter;
    FakeAsyncLogin login;
    FakeClock clock;
    StrictMock<MockLoginRefusalListener> mockLoginRefusalListener;
    ::testing::NiceMock<MockTokenSentListener> mockTokenSentListener;
    TokenSessionMessageSender sender{mockPayloadSocketWriter, MessageSerializer{}, login, clock, LoginTimeoutMilliseconds, mockLoginRefusalListener, mockTokenSentListener};

    // La première connexion est passée : elle a envoyé `auth` avec ce jeton, le dernier connu. Toute ouverture suivante demande un login.
    void TheFirstConnectionUsedTheStartupToken(const std::string &startupToken)
    {
        sender.UpdateToken(startupToken);
        EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith(startupToken))).Times(1);
        sender.SendAuth();
        sender.OnConnectionClosed();
        ASSERT_TRUE(::testing::Mock::VerifyAndClearExpectations(&mockPayloadSocketWriter));
        ASSERT_EQ(login.starts, 0);
    }
};

// ---- Première ouverture : le jeton du login de `setup()`, sans second login (US-FW-005 CA-9) ----

TEST_F(TokenSessionMessageSenderTest, SendsAuthCarryingTheStartupTokenWithoutAnyLoginWhenTheFirstConnectionOpens)
{
    sender.UpdateToken("startup-token");

    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("startup-token"))).Times(1);

    sender.SendAuth();

    EXPECT_EQ(login.starts, 0);
}

TEST_F(TokenSessionMessageSenderTest, StartsALoginWithoutSendingAnythingWhenTheSecondConnectionOpens)
{
    TheFirstConnectionUsedTheStartupToken("startup-token");

    sender.SendAuth();

    EXPECT_EQ(login.starts, 1);
    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, RenewsTheSessionOpenedWithTheStartupToken)
{
    sender.UpdateToken("startup-token");
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("startup-token"))).Times(1);
    sender.SendAuth();
    sender.SendAuthRefresh();
    login.Finish(AFreshToken("renewed-token"));

    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthRefreshWith("renewed-token"))).Times(1);

    EXPECT_TRUE(sender.PollLogin());
}

// ---- Login d'ouverture (US-FW-005 CA-9, CA-12) ----

TEST_F(TokenSessionMessageSenderTest, StartsALoginWithoutSendingAnythingWhenAConnectionOpens)
{
    sender.SendAuth();

    EXPECT_EQ(login.starts, 1);
    EXPECT_TRUE(login.IsInFlight());
}

TEST_F(TokenSessionMessageSenderTest, SendsNothingWhileTheLoginIsInFlight)
{
    sender.SendAuth();

    EXPECT_FALSE(sender.PollLogin());
    clock.Advance(LoginTimeoutMilliseconds - 1);
    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, SendsAuthCarryingAFreshlyFetchedToken)
{
    TheFirstConnectionUsedTheStartupToken("startup-token");
    sender.SendAuth();
    login.Finish(AFreshToken("fresh-token"));

    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("fresh-token"))).Times(1);

    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, SendsAuthOnlyOnceWhenTheLoginEnded)
{
    sender.SendAuth();
    login.Finish(AFreshToken("fresh-token"));

    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("fresh-token"))).Times(1);

    sender.PollLogin();
    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, FetchesAFreshTokenOnEveryAuth)
{
    sender.SendAuth();
    login.Finish(AFreshToken("first-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("first-token"))).Times(1);
    sender.PollLogin();

    sender.OnConnectionClosed();
    sender.SendAuth();
    login.Finish(AFreshToken("second-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("second-token"))).Times(1);
    sender.PollLogin();

    EXPECT_EQ(login.starts, 2);
}

TEST_F(TokenSessionMessageSenderTest, SendsAuthCarryingTheLastKnownTokenWhenTheFetchFails)
{
    TheFirstConnectionUsedTheStartupToken("any-token");
    sender.SendAuth();
    login.Finish(ALoginThatFailed);

    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("any-token"))).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, SendsAuthCarryingTheLastKnownTokenWhenTheFetchReturnsNoToken)
{
    TheFirstConnectionUsedTheStartupToken("any-token");
    sender.SendAuth();
    login.Finish(ALoginWithoutToken);

    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("any-token"))).Times(1);

    sender.PollLogin();
}

// Un `400` ne se corrigera pas en réessayant : comme le `401`, il arrête le buzzer au lieu d'envoyer `auth` avec le dernier token.
TEST_F(TokenSessionMessageSenderTest, SendsNoAuthAndReportsTheRefusalWhenTheLoginIsRejected)
{
    TheFirstConnectionUsedTheStartupToken("any-token");
    sender.SendAuth();
    login.Finish(ARejectedLogin);

    EXPECT_CALL(mockLoginRefusalListener, OnLoginRefused()).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, SendsNoAuthAndReportsTheRefusalWhenTheLoginIsRefused)
{
    TheFirstConnectionUsedTheStartupToken("any-token");
    sender.SendAuth();
    login.Finish(ARefusedLogin);

    EXPECT_CALL(mockLoginRefusalListener, OnLoginRefused()).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, SendsAuthCarryingTheLastKnownTokenWhenTheLoginExceedsFiveSeconds)
{
    TheFirstConnectionUsedTheStartupToken("any-token");
    sender.SendAuth();
    clock.Advance(LoginTimeoutMilliseconds - 1);
    EXPECT_FALSE(sender.PollLogin());
    clock.Advance(1);

    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("any-token"))).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, AbandonsTheLoginThatExceededFiveSeconds)
{
    sender.SendAuth();
    clock.Advance(LoginTimeoutMilliseconds);
    EXPECT_CALL(mockPayloadSocketWriter, Write(::testing::_)).Times(1);

    sender.PollLogin();

    EXPECT_EQ(login.abandons, 1);
    EXPECT_FALSE(login.IsInFlight());
}

TEST_F(TokenSessionMessageSenderTest, MeasuresTheFiveSecondsFromTheStartOfTheLogin)
{
    clock.Advance(12345);
    sender.SendAuth();
    clock.Advance(LoginTimeoutMilliseconds - 1);

    EXPECT_FALSE(sender.PollLogin());
    EXPECT_EQ(login.abandons, 0);
}

TEST_F(TokenSessionMessageSenderTest, MeasuresTheFiveSecondsAcrossTheOverflowOfTheClock)
{
    clock.SetNow(ULONG_MAX - 1000);
    sender.SendAuth();
    clock.Advance(500);
    EXPECT_FALSE(sender.PollLogin());
    EXPECT_EQ(login.abandons, 0);
    clock.Advance(LoginTimeoutMilliseconds - 501);

    EXPECT_FALSE(sender.PollLogin());
    EXPECT_EQ(login.abandons, 0);

    clock.Advance(1);
    EXPECT_CALL(mockPayloadSocketWriter, Write(::testing::_)).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, SendsNothingWhenTheLoginEndsAfterTheConnectionClosed)
{
    TheFirstConnectionUsedTheStartupToken("any-token");
    sender.SendAuth();
    sender.OnConnectionClosed();
    login.Finish(AFreshToken("late-token"));

    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, SendsNothingWhenTheLoginFailsAfterTheConnectionClosed)
{
    sender.SendAuth();
    sender.OnConnectionClosed();
    login.Finish(ALoginThatFailed);

    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, SendsNothingWhenTheLoginTimesOutAfterTheConnectionClosed)
{
    sender.SendAuth();
    sender.OnConnectionClosed();
    clock.Advance(LoginTimeoutMilliseconds);

    EXPECT_FALSE(sender.PollLogin());
    EXPECT_EQ(login.abandons, 1);
}

TEST_F(TokenSessionMessageSenderTest, KeepsTheFreshTokenOfALoginEndedAfterTheConnectionClosedAsTheLastKnownToken)
{
    TheFirstConnectionUsedTheStartupToken("startup-token");
    sender.SendAuth();
    sender.OnConnectionClosed();
    login.Finish(AFreshToken("late-token"));
    sender.PollLogin();

    sender.SendAuth();
    login.Finish(ALoginThatFailed);

    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("late-token"))).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, IgnoresTheRefusalOfALoginEndedAfterTheConnectionClosed)
{
    sender.SendAuth();
    sender.OnConnectionClosed();
    login.Finish(ARefusedLogin);

    EXPECT_CALL(mockLoginRefusalListener, OnLoginRefused()).Times(0);

    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, AbandonsTheLoginInFlightWhenANewConnectionOpens)
{
    sender.SendAuth();
    sender.OnConnectionClosed();
    sender.SendAuth();

    EXPECT_EQ(login.abandons, 1);
    EXPECT_EQ(login.starts, 2);
    EXPECT_TRUE(login.IsInFlight());
}

TEST_F(TokenSessionMessageSenderTest, KeepsNoTokenFromTheLoginAbandonedByANewConnection)
{
    TheFirstConnectionUsedTheStartupToken("startup-token");
    sender.SendAuth();
    login.Finish(AFreshToken("abandoned-token"));
    sender.OnConnectionClosed();
    sender.SendAuth();
    login.Finish(ALoginThatFailed);

    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("startup-token"))).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, PollsNothingWhenNoLoginIsInFlight)
{
    clock.Advance(2 * LoginTimeoutMilliseconds);

    EXPECT_FALSE(sender.PollLogin());
    EXPECT_EQ(login.abandons, 0);
}

// ---- Login de renouvellement (US-FW-007 CA-2, CA-3, CA-4, CA-5, CA-8, CA-9) ----

TEST_F(TokenSessionMessageSenderTest, StartsALoginWithoutSendingAnythingWhenTheHubAnnouncesTheExpiry)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();

    sender.SendAuthRefresh();

    EXPECT_EQ(login.starts, 2);
    EXPECT_TRUE(login.IsInFlight());
    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, SendsAuthRefreshCarryingAFreshlyFetchedTokenNeverTheOldOne)
{
    TheFirstConnectionUsedTheStartupToken("old-token");
    sender.SendAuth();
    login.Finish(AFreshToken("old-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("old-token"))).Times(1);
    sender.PollLogin();

    sender.SendAuthRefresh();
    login.Finish(AFreshToken("fresh-token"));

    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthRefreshWith("fresh-token"))).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, ReportsTheAuthRefreshAsSentOnceItCarriesAFreshToken)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(::testing::_)).Times(2);
    sender.PollLogin();

    sender.SendAuthRefresh();
    login.Finish(AFreshToken("fresh-token"));

    EXPECT_TRUE(sender.PollLogin());
    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, SendsNoAuthRefreshWhenTheRenewalLoginFails)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();

    sender.SendAuthRefresh();
    login.Finish(ALoginThatFailed);

    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, SendsNoAuthRefreshWhenTheRenewalLoginReturnsNoToken)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();

    sender.SendAuthRefresh();
    login.Finish(ALoginWithoutToken);

    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, SendsNoAuthRefreshAndStopsNothingWhenTheRenewalLoginIsRejected)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();

    sender.SendAuthRefresh();
    login.Finish(ARejectedLogin);

    EXPECT_CALL(mockLoginRefusalListener, OnLoginRefused()).Times(0);

    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, SendsNoAuthRefreshAndStopsNothingWhenTheRenewalLoginIsRefused)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();

    sender.SendAuthRefresh();
    login.Finish(ARefusedLogin);

    EXPECT_CALL(mockLoginRefusalListener, OnLoginRefused()).Times(0);

    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, SendsNoAuthRefreshAndAbandonsTheRenewalLoginThatExceedsFiveSeconds)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();

    sender.SendAuthRefresh();
    clock.Advance(LoginTimeoutMilliseconds - 1);
    EXPECT_FALSE(sender.PollLogin());
    clock.Advance(1);

    EXPECT_FALSE(sender.PollLogin());
    EXPECT_EQ(login.abandons, 1);
    EXPECT_FALSE(login.IsInFlight());
}

TEST_F(TokenSessionMessageSenderTest, SendsAuthCarryingTheRenewedTokenWhenTheFetchFailsAfterARenewal)
{
    TheFirstConnectionUsedTheStartupToken("startup-token");
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();
    sender.SendAuthRefresh();
    login.Finish(AFreshToken("renewed-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthRefreshWith("renewed-token"))).Times(1);
    sender.PollLogin();

    sender.OnConnectionClosed();
    sender.SendAuth();
    login.Finish(ALoginThatFailed);

    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("renewed-token"))).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, IgnoresTheAnnouncementOfTheExpiryWhileTheOpeningLoginIsInFlight)
{
    TheFirstConnectionUsedTheStartupToken("startup-token");
    sender.SendAuth();

    sender.SendAuthRefresh();

    EXPECT_EQ(login.starts, 1);
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    EXPECT_FALSE(sender.PollLogin());
    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, IgnoresTheAnnouncementOfTheExpiryWhileARenewalLoginIsInFlight)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();

    sender.SendAuthRefresh();
    sender.SendAuthRefresh();
    sender.SendAuthRefresh();

    EXPECT_EQ(login.starts, 2);
    EXPECT_EQ(login.abandons, 0);
    login.Finish(AFreshToken("renewed-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthRefreshWith("renewed-token"))).Times(1);
    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, RenewsAgainWhenTheAnnouncementArrivesAfterASuccessfulRenewalLogin)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();
    sender.SendAuthRefresh();
    login.Finish(AFreshToken("renewed-1"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthRefreshWith("renewed-1"))).Times(1);
    sender.PollLogin();

    sender.SendAuthRefresh();
    login.Finish(AFreshToken("renewed-2"));

    EXPECT_EQ(login.starts, 3);
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthRefreshWith("renewed-2"))).Times(1);
    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, RenewsAgainWhenTheAnnouncementArrivesAfterAFailedRenewalLogin)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();
    sender.SendAuthRefresh();
    login.Finish(ALoginThatFailed);
    sender.PollLogin();

    sender.SendAuthRefresh();

    EXPECT_EQ(login.starts, 3);
    EXPECT_TRUE(login.IsInFlight());
}

TEST_F(TokenSessionMessageSenderTest, SendsNothingWhenTheRenewalLoginEndsAfterTheConnectionClosed)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();
    sender.SendAuthRefresh();
    sender.OnConnectionClosed();
    login.Finish(AFreshToken("late-token"));

    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, KeepsTheFreshTokenOfARenewalLoginEndedAfterTheConnectionClosedAsTheLastKnownToken)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();
    sender.SendAuthRefresh();
    sender.OnConnectionClosed();
    login.Finish(AFreshToken("late-token"));
    sender.PollLogin();

    sender.SendAuth();
    login.Finish(ALoginThatFailed);

    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("late-token"))).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, IgnoresTheRefusalOfARenewalLoginEndedAfterTheConnectionClosed)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();
    sender.SendAuthRefresh();
    sender.OnConnectionClosed();
    login.Finish(ARefusedLogin);

    EXPECT_CALL(mockLoginRefusalListener, OnLoginRefused()).Times(0);

    EXPECT_FALSE(sender.PollLogin());
}

TEST_F(TokenSessionMessageSenderTest, AbandonsTheRenewalLoginInFlightWhenANewConnectionOpensAndStartsAFreshLogin)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();
    sender.SendAuthRefresh();
    login.Finish(AFreshToken("abandoned-token"));
    sender.OnConnectionClosed();

    sender.SendAuth();
    login.Finish(ALoginThatFailed);

    EXPECT_EQ(login.abandons, 1);
    EXPECT_EQ(login.starts, 3);
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token"))).Times(1);
    sender.PollLogin();
}

TEST(LoginRefusalHaltTest, NetworkIsNotHaltedBeforeAnyRefusal)
{
    ::testing::StrictMock<MockScreen> mockScreen;
    LoginOutcomeDisplay loginOutcomeDisplay{mockScreen};
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    LoginRefusalHalt halt{loginOutcomeDisplay, networkHalt};

    EXPECT_FALSE(networkHalt.IsHalted());
}

TEST(LoginRefusalHaltTest, HaltsTheNetworkAndShowsTheRefusalScreenWhenTheLoginIsRefused)
{
    MockScreen mockScreen;
    LoginOutcomeDisplay loginOutcomeDisplay{mockScreen};
    ::testing::NiceMock<MockConnectionCloser> mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    LoginRefusalHalt halt{loginOutcomeDisplay, networkHalt};

    EXPECT_CALL(mockScreen, Display(ScreenPresenter{}.TopBarForInit(), ScreenModel{ScreenPresenter{}.ScreenForLoginRefused()})).Times(1);

    halt.OnLoginRefused();

    EXPECT_TRUE(networkHalt.IsHalted());
}

TEST(LoginRefusalHaltTest, ClosesTheConnectionWhenTheLoginIsRefused)
{
    ::testing::NiceMock<MockScreen> mockScreen;
    LoginOutcomeDisplay loginOutcomeDisplay{mockScreen};
    MockConnectionCloser mockConnectionCloser;
    NetworkHalt networkHalt{mockConnectionCloser};
    LoginRefusalHalt halt{loginOutcomeDisplay, networkHalt};

    EXPECT_CALL(mockConnectionCloser, Close()).Times(1);

    halt.OnLoginRefused();
}

class MockNetworkLoop : public NetworkLoop
{
public:
    MOCK_METHOD(void, Loop, (), (override));
};

class MockSessionPoller : public SessionPoller
{
public:
    MOCK_METHOD(void, PollSession, (), (override));
};

TEST(SessionPollingNetworkLoopTest, RunsTheNetworkThenPollsTheSessionOnEveryTurn)
{
    MockNetworkLoop mockNetworkLoop;
    MockSessionPoller mockSessionPoller;
    SessionPollingNetworkLoop loop{mockNetworkLoop, mockSessionPoller};
    ::testing::InSequence inSequence;

    EXPECT_CALL(mockNetworkLoop, Loop()).Times(1);
    EXPECT_CALL(mockSessionPoller, PollSession()).Times(1);
    EXPECT_CALL(mockNetworkLoop, Loop()).Times(1);
    EXPECT_CALL(mockSessionPoller, PollSession()).Times(1);

    loop.Loop();
    loop.Loop();
}

// ---- Le jeton envoyé est signalé (US-FW-021 CA-12, constat 11) ----

TEST_F(TokenSessionMessageSenderTest, SignalsTheStartupTokenCarriedByTheFirstAuth)
{
    sender.UpdateToken("startup-token");
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("startup-token")));

    EXPECT_CALL(mockTokenSentListener, OnTokenSent("startup-token", TokenKind::Auth)).Times(1);

    sender.SendAuth();
}

TEST_F(TokenSessionMessageSenderTest, SignalsTheFreshTokenCarriedByTheAuth)
{
    TheFirstConnectionUsedTheStartupToken("startup-token");
    sender.SendAuth();
    login.Finish(AFreshToken("fresh-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("fresh-token")));

    EXPECT_CALL(mockTokenSentListener, OnTokenSent("fresh-token", TokenKind::Auth)).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, SignalsTheLastKnownTokenCarriedByTheAuthWhenTheFetchFails)
{
    TheFirstConnectionUsedTheStartupToken("any-token");
    sender.SendAuth();
    login.Finish(ALoginThatFailed);
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("any-token")));

    EXPECT_CALL(mockTokenSentListener, OnTokenSent("any-token", TokenKind::Auth)).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, SignalsTheFreshTokenCarriedByTheAuthRefresh)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(::testing::_)).Times(2);
    sender.PollLogin();
    sender.SendAuthRefresh();
    login.Finish(AFreshToken("fresh-token"));

    EXPECT_CALL(mockTokenSentListener, OnTokenSent("fresh-token", TokenKind::Refresh)).Times(1);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, SignalsNoTokenWhileTheLoginIsInFlight)
{
    TheFirstConnectionUsedTheStartupToken("any-token");
    EXPECT_CALL(mockTokenSentListener, OnTokenSent(::testing::_, ::testing::_)).Times(0);

    sender.SendAuth();
    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, SignalsNoTokenWhenTheOpeningLoginIsRefused)
{
    TheFirstConnectionUsedTheStartupToken("any-token");
    sender.SendAuth();
    login.Finish(ARefusedLogin);
    EXPECT_CALL(mockLoginRefusalListener, OnLoginRefused());
    EXPECT_CALL(mockTokenSentListener, OnTokenSent(::testing::_, ::testing::_)).Times(0);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, SignalsNoTokenWhenTheOpeningLoginEndsAfterTheConnectionClosed)
{
    TheFirstConnectionUsedTheStartupToken("any-token");
    sender.SendAuth();
    sender.OnConnectionClosed();
    login.Finish(AFreshToken("late-token"));
    EXPECT_CALL(mockTokenSentListener, OnTokenSent(::testing::_, ::testing::_)).Times(0);

    sender.PollLogin();
}

class RenewalWithoutAuthRefreshTest : public TokenSessionMessageSenderTest, public ::testing::WithParamInterface<LoginResult>
{
};

// Échec, `200` sans token, `401` : aucun `auth_refresh` part, donc aucun jeton n'est signalé (le dernier jeton connu n'est pas renvoyé).
TEST_P(RenewalWithoutAuthRefreshTest, SignalsNoToken)
{
    TheFirstConnectionUsedTheStartupToken("old-token");
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token")));
    EXPECT_CALL(mockTokenSentListener, OnTokenSent("opening-token", TokenKind::Auth)).Times(1);
    sender.PollLogin();
    sender.SendAuthRefresh();
    login.Finish(GetParam());

    EXPECT_CALL(mockTokenSentListener, OnTokenSent(::testing::_, ::testing::_)).Times(0);

    sender.PollLogin();
}

INSTANTIATE_TEST_SUITE_P(Renewal, RenewalWithoutAuthRefreshTest, ::testing::Values(ALoginThatFailed, ALoginWithoutToken, ARefusedLogin, ARejectedLogin));

TEST_F(TokenSessionMessageSenderTest, SignalsNoTokenWhenTheRenewalLoginExceedsFiveSeconds)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token")));
    sender.PollLogin();
    sender.SendAuthRefresh();
    clock.Advance(LoginTimeoutMilliseconds);
    EXPECT_CALL(mockTokenSentListener, OnTokenSent(::testing::_, ::testing::_)).Times(0);

    sender.PollLogin();
}

TEST_F(TokenSessionMessageSenderTest, SignalsNoTokenWhenTheRenewalLoginEndsAfterTheConnectionClosed)
{
    sender.SendAuth();
    login.Finish(AFreshToken("opening-token"));
    EXPECT_CALL(mockPayloadSocketWriter, Write(AuthWith("opening-token")));
    sender.PollLogin();
    sender.SendAuthRefresh();
    sender.OnConnectionClosed();
    login.Finish(AFreshToken("late-token"));
    EXPECT_CALL(mockTokenSentListener, OnTokenSent(::testing::_, ::testing::_)).Times(0);

    sender.PollLogin();
}

// ---- Jeton courant : le dernier accepté par le hub (US-FW-021 CA-12, constat 11) ----

class AcceptedTokenTrackerTest : public ::testing::Test
{
protected:
    AcceptedTokenTracker tracker;
};

TEST_F(AcceptedTokenTrackerTest, GivesNoTokenBeforeTheFirstAuthSuccess)
{
    tracker.OnTokenSent("opening-token", TokenKind::Auth);

    EXPECT_EQ(tracker.CurrentToken(), "");
}

TEST_F(AcceptedTokenTrackerTest, TheTokenOfTheAuthBecomesCurrentAtItsAuthSuccess)
{
    tracker.OnTokenSent("opening-token", TokenKind::Auth);

    tracker.OnAuthSuccess();

    EXPECT_EQ(tracker.CurrentToken(), "opening-token");
}

TEST_F(AcceptedTokenTrackerTest, AnAuthRefreshWaitingForItsAuthSuccessKeepsTheTokenAcceptedBefore)
{
    tracker.OnTokenSent("opening-token", TokenKind::Auth);
    tracker.OnAuthSuccess();

    tracker.OnTokenSent("renewed-token", TokenKind::Refresh);

    EXPECT_EQ(tracker.CurrentToken(), "opening-token");
}

TEST_F(AcceptedTokenTrackerTest, TheTokenOfAnAuthRefreshBecomesCurrentAtItsAuthSuccess)
{
    tracker.OnTokenSent("opening-token", TokenKind::Auth);
    tracker.OnAuthSuccess();
    tracker.OnTokenSent("renewed-token", TokenKind::Refresh);

    tracker.OnAuthSuccess();

    EXPECT_EQ(tracker.CurrentToken(), "renewed-token");
}

TEST_F(AcceptedTokenTrackerTest, TwoAuthRefreshInFlightBecomeCurrentInTheOrderTheyWereSent)
{
    tracker.OnTokenSent("opening-token", TokenKind::Auth);
    tracker.OnAuthSuccess();
    tracker.OnTokenSent("first-renewed-token", TokenKind::Refresh);
    tracker.OnTokenSent("second-renewed-token", TokenKind::Refresh);

    tracker.OnAuthSuccess();
    std::string afterTheFirstReply = tracker.CurrentToken();
    tracker.OnAuthSuccess();

    EXPECT_EQ(afterTheFirstReply, "first-renewed-token");
    EXPECT_EQ(tracker.CurrentToken(), "second-renewed-token");
}

TEST_F(AcceptedTokenTrackerTest, TheReplyToATokenSentOnAClosedConnectionNeverComes)
{
    tracker.OnTokenSent("opening-token", TokenKind::Auth);
    tracker.OnAuthSuccess();
    tracker.OnTokenSent("renewed-token-of-the-closed-connection", TokenKind::Refresh);
    tracker.OnConnectionEstablished();
    tracker.OnTokenSent("reopening-token", TokenKind::Auth);

    tracker.OnAuthSuccess();

    EXPECT_EQ(tracker.CurrentToken(), "reopening-token");
}

TEST_F(AcceptedTokenTrackerTest, ANewConnectionKeepsTheTokenAcceptedBeforeUntilItsOwnAuthSuccess)
{
    tracker.OnTokenSent("opening-token", TokenKind::Auth);
    tracker.OnAuthSuccess();

    tracker.OnConnectionEstablished();
    tracker.OnTokenSent("reopening-token", TokenKind::Auth);

    EXPECT_EQ(tracker.CurrentToken(), "opening-token");
}

TEST_F(AcceptedTokenTrackerTest, AnAuthSuccessWithoutATokenWaitingForItKeepsTheAcceptedToken)
{
    tracker.OnTokenSent("opening-token", TokenKind::Auth);
    tracker.OnAuthSuccess();

    tracker.OnAuthSuccess();

    EXPECT_EQ(tracker.CurrentToken(), "opening-token");
}

// L'ordre des réponses est écrit ici seul : le gestionnaire de connexion demande au suivi si un `auth_success` répond à un `auth_refresh` (US-FW-007 CA-6).
TEST_F(AcceptedTokenTrackerTest, TheAuthSuccessAnsweringAnAuthIsNotTheReplyToAnAuthRefresh)
{
    tracker.OnTokenSent("opening-token", TokenKind::Auth);

    EXPECT_FALSE(tracker.OnAuthSuccess());
}

TEST_F(AcceptedTokenTrackerTest, TheAuthSuccessAnsweringAnAuthRefreshSaysSo)
{
    tracker.OnTokenSent("opening-token", TokenKind::Auth);
    tracker.OnAuthSuccess();
    tracker.OnTokenSent("renewed-token", TokenKind::Refresh);

    EXPECT_TRUE(tracker.OnAuthSuccess());
}

TEST_F(AcceptedTokenTrackerTest, EveryReplyOfABurstOfAuthRefreshSaysSoAndTheNextAuthSuccessDoesNot)
{
    tracker.OnTokenSent("first-renewed-token", TokenKind::Refresh);
    tracker.OnTokenSent("second-renewed-token", TokenKind::Refresh);

    EXPECT_TRUE(tracker.OnAuthSuccess());
    EXPECT_TRUE(tracker.OnAuthSuccess());
    EXPECT_FALSE(tracker.OnAuthSuccess());
}

TEST_F(AcceptedTokenTrackerTest, AnAuthSuccessWithoutATokenWaitingForItIsTheReplyToNoAuthRefresh)
{
    EXPECT_FALSE(tracker.OnAuthSuccess());
}

TEST_F(AcceptedTokenTrackerTest, AnAuthRefreshLeftUnansweredDoesNotMakeTheAuthSuccessOfTheNextConnectionTheReplyToAnAuthRefresh)
{
    tracker.OnTokenSent("renewed-token-of-the-closed-connection", TokenKind::Refresh);
    tracker.OnConnectionEstablished();
    tracker.OnTokenSent("reopening-token", TokenKind::Auth);

    EXPECT_FALSE(tracker.OnAuthSuccess());
}

TEST_F(AcceptedTokenTrackerTest, AnAuthRefreshSentBeforeTheReplyToTheAuthDoesNotTakeTheReplyToTheAuth)
{
    tracker.OnTokenSent("opening-token", TokenKind::Auth);
    tracker.OnTokenSent("renewed-token", TokenKind::Refresh);

    EXPECT_FALSE(tracker.OnAuthSuccess());
    EXPECT_TRUE(tracker.OnAuthSuccess());
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
