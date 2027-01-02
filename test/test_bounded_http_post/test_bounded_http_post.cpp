#include <gtest/gtest.h>

#include <string>
#include "../mocks/HttpConnectionFakes.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/StationFakes.h"
#include "BoundedHttpPost.h"

// Le `POST` du login, borné en tout (US-FW-005 CA-8).
namespace
{
constexpr unsigned long Timeout = 5000;
const std::string LoginUrl = "https://192.168.0.12:3001/api/v1/token";
const std::string LoginBody = "{\"username\":\"buzzer01\"}";
const std::string TokenHead = "HTTP/1.1 200 OK\r\ncontent-type: application/json; charset=utf-8\r\ncontent-length: 15\r\n\r\n";
const std::string TokenBody = "{\"token\":\"abc\"}";

class BoundedHttpPostTest : public ::testing::Test
{
protected:
    FakeClock clock;
    ClockAdvancingSleeper sleeper{clock};
    FakeHttpConnection hub{clock};

    HttpResponse Post(const std::string &url = LoginUrl)
    {
        return BoundedHttpPost::Send(hub, url, LoginBody, clock, sleeper, Timeout);
    }
};
}

TEST_F(BoundedHttpPostTest, SendsTheJsonBodyToTheHubOfTheUrl)
{
    hub.answer = {{0, TokenHead + TokenBody}};

    Post();

    EXPECT_EQ("192.168.0.12", hub.host);
    EXPECT_EQ(3001, hub.port);
    EXPECT_EQ("POST /api/v1/token HTTP/1.1\r\nHost: 192.168.0.12:3001\r\nContent-Type: application/json\r\nContent-Length: 23\r\nConnection: close\r\n\r\n" + LoginBody, hub.sent);
}

TEST_F(BoundedHttpPostTest, ReturnsTheStatusAndTheBodyOfTheAnswer)
{
    hub.answer = {{300, TokenHead + "{\"token\""}, {450, ":\"abc\"}"}};

    const HttpResponse response = Post();

    EXPECT_EQ(200, response.status);
    EXPECT_EQ(TokenBody, response.body);
}

class AnswerThatStopsTest : public BoundedHttpPostTest, public ::testing::WithParamInterface<std::string>
{
};

// Le hub se tait, connexion ouverte : sans cette borne, le buzzer resterait sur « Connexion… » sans fin.
TEST_P(AnswerThatStopsTest, GivesUpWhenTheTimeIsUp)
{
    hub.answer = {{200, GetParam()}};

    EXPECT_EQ(-1, Post().status);
    EXPECT_EQ(Timeout, clock.NowMilliseconds());
}

INSTANTIATE_TEST_SUITE_P(Answers, AnswerThatStopsTest, ::testing::Values("", "HTTP/1.1 200 OK\r\ncontent-le", TokenHead, TokenHead + "{\"token\""));

// Un délai qui repart à chaque morceau ne finirait jamais.
TEST_F(BoundedHttpPostTest, GivesUpWhenTheTimeIsUpEvenIfBytesKeepComing)
{
    hub.answer = {{0, "HTTP/1.1 200 OK\r\ncontent-length: 10\r\n\r\n"}};
    for (unsigned long at = 0; at < 2 * Timeout; at += 1000)
        hub.answer.push_back({at, "x"});

    EXPECT_EQ(-1, Post().status);
    EXPECT_EQ(Timeout, clock.NowMilliseconds());
}

TEST_F(BoundedHttpPostTest, KeepsAnAnswerThatEndsJustBeforeTheTimeIsUp)
{
    hub.answer = {{0, TokenHead}, {Timeout - 10, TokenBody}};

    EXPECT_EQ(200, Post().status);
}

// La poignée de main a pris tout le temps : l'appelant a déjà abandonné ce login, le hub ne doit pas le recevoir.
TEST_F(BoundedHttpPostTest, SendsNothingWhenTheConnectionTookAllTheTime)
{
    hub.openingTakes = Timeout;

    EXPECT_EQ(-1, Post().status);
    EXPECT_EQ("", hub.sent);
}

TEST_F(BoundedHttpPostTest, GivesTheConnectionNoMoreThanItsOwnTime)
{
    hub.openingTakes = Timeout - 10;
    hub.answer = {{0, TokenHead + TokenBody}};

    EXPECT_EQ(200, Post().status);
    EXPECT_EQ(Timeout, hub.openingTimeout);
}

TEST_F(BoundedHttpPostTest, SendsNothingToAnUnreachableHub)
{
    hub.reachable = false;

    EXPECT_EQ(-1, Post().status);
    EXPECT_EQ("", hub.sent);
}

class BrokenAnswerTest : public BoundedHttpPostTest, public ::testing::WithParamInterface<std::string>
{
};

// Un échec se sait tout de suite : l'essai suivant n'attend pas la fin du délai.
TEST_P(BrokenAnswerTest, FailsAtOnceWhenTheHubClosesTheConnection)
{
    hub.answer = {{0, GetParam()}};
    hub.closesAt = 100;

    EXPECT_EQ(-1, Post().status);
    EXPECT_EQ(100u, clock.NowMilliseconds());
}

INSTANTIATE_TEST_SUITE_P(Answers, BrokenAnswerTest, ::testing::Values("", "HTTP/1.1 200 OK\r\ncontent-le", TokenHead, TokenHead + "{\"token\""));

TEST_F(BoundedHttpPostTest, FailsAtOnceOnAnAnswerThatIsNotHttp)
{
    hub.answer = {{0, "SSH-2.0-OpenSSH\r\n"}};

    EXPECT_EQ(-1, Post().status);
    EXPECT_EQ(0u, clock.NowMilliseconds());
}

TEST_F(BoundedHttpPostTest, ReadsTheWholeAnswerOfAConnectionAlreadyClosed)
{
    hub.answer = {{0, TokenHead + TokenBody}};
    hub.closesAt = 0;

    EXPECT_EQ(TokenBody, Post().body);
}

TEST_F(BoundedHttpPostTest, ReadsNoAnswerWhenTheRequestDidNotLeave)
{
    hub.writable = false;
    hub.answer = {{0, TokenHead + TokenBody}};

    EXPECT_EQ(-1, Post().status);
}

TEST_F(BoundedHttpPostTest, NeverConnectsToAnUrlThatIsNotHttps)
{
    EXPECT_EQ(-1, Post("http://192.168.0.12:3001/api/v1/token").status);
    EXPECT_EQ("", hub.host);
}

// Sans `Content-Length`, la fermeture marque la fin du corps.
TEST_F(BoundedHttpPostTest, ReadsUntilTheHubClosesAnAnswerWithoutLength)
{
    hub.answer = {{0, "HTTP/1.1 200 OK\r\n\r\n"}, {50, TokenBody}};
    hub.closesAt = 100;

    EXPECT_EQ(TokenBody, Post().body);
}

TEST_F(BoundedHttpPostTest, MeasuresItsTimeAcrossTheOverflowOfTheClock)
{
    clock.SetNow(static_cast<unsigned long>(-1000));
    hub.answer = {{0, TokenHead + TokenBody}};

    EXPECT_EQ(200, Post().status);
}

// Le refus doit arriver tel quel : pris pour un `200` sans jeton, il serait réessayé sans fin.
TEST_F(BoundedHttpPostTest, ReturnsTheStatusOfARefusal)
{
    hub.answer = {{0, "HTTP/1.1 401 Unauthorized\r\ncontent-length: 2\r\n\r\n{}"}};

    const HttpResponse response = Post();

    EXPECT_EQ(401, response.status);
    EXPECT_EQ("{}", response.body);
}

// Un jeton tient en quelques centaines d'octets : au-delà du plafond, la réponse n'est pas gardée en mémoire.
TEST_F(BoundedHttpPostTest, KeepsABodyOfTwoKibibytes)
{
    hub.answer = {{0, "HTTP/1.1 200 OK\r\ncontent-length: 2048\r\n\r\n" + std::string(2048, 'x')}};

    EXPECT_EQ(2048u, Post().body.size());
}

TEST_F(BoundedHttpPostTest, FailsAtOnceOnABodyOfMoreThanTwoKibibytes)
{
    hub.answer = {{0, "HTTP/1.1 200 OK\r\ncontent-length: 2049\r\n\r\n" + std::string(2049, 'x')}};

    EXPECT_EQ(-1, Post().status);
    EXPECT_EQ(0u, clock.NowMilliseconds());
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
