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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
