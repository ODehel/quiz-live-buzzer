#include <gtest/gtest.h>

#include <vector>
#include "../mocks/ConfigurationFakes.h"
#include "../mocks/DiscoveryFakes.h"
#include "../mocks/LoginFakes.h"
#include "../mocks/StationFakes.h"
#include "HubAddress.h"
#include "HubFollowingSleeper.h"
#include "HubLocation.h"
#include "HubSearch.h"

const HubAddress OldHub{"192.168.0.12", 3000};
const HubAddress NewHub{"192.168.0.57", 3000};
const HubAddress OtherPortHub{"192.168.0.12", 3100};

// US-FW-023 CA-9 : l'attente entre deux essais du login de `setup()` cherche le hub, un hub venu d'ailleurs est adopté.
class HubFollowingSleeperTest : public ::testing::Test
{
protected:
    FakeClock clock;
    ClockAdvancingSleeper innerSleeper{clock};
    FakeDiscoverySocket socket{clock};
    HubSearch hubSearch{socket, clock};
    FakeTaskLock lock;
    HubLocation hubLocation{lock};
    HubFollowingSleeper sleeper{innerSleeper, hubSearch, hubLocation};

    void SetUp() override
    {
        hubLocation.Set(OldHub);
    }
};

TEST_F(HubFollowingSleeperTest, AsksTheNetworkForTheHubEverySecondWhileWaiting)
{
    sleeper.Sleep(5000);

    EXPECT_EQ(socket.sent, (std::vector<SentRequest>{RequestAt(100), RequestAt(1100), RequestAt(2100), RequestAt(3100), RequestAt(4100)}));
}

TEST_F(HubFollowingSleeperTest, WaitsTheWholeDelayWhenNoHubAnswers)
{
    sleeper.Sleep(5000);

    EXPECT_EQ(clock.NowMilliseconds(), 5000u);
    EXPECT_EQ(hubLocation.Get(), OldHub);
}

TEST_F(HubFollowingSleeperTest, AdoptsTheHubThatAnswersFromAnotherAddressAndStopsWaiting)
{
    socket.Schedule(1500, HubAnswerText, NewHub.host);

    sleeper.Sleep(5000);

    EXPECT_EQ(hubLocation.Get(), NewHub);
    EXPECT_EQ(clock.NowMilliseconds(), 1500u);
}

TEST_F(HubFollowingSleeperTest, AdoptsTheHubThatAnswersWithAnotherPort)
{
    socket.Schedule(1500, R"({"service":"buzzolive-hub","port":3100})", OldHub.host);

    sleeper.Sleep(5000);

    EXPECT_EQ(hubLocation.Get(), OtherPortHub);
    EXPECT_EQ(clock.NowMilliseconds(), 1500u);
}

TEST_F(HubFollowingSleeperTest, KeepsWaitingWhenTheKnownHubAnswers)
{
    socket.Schedule(1500, HubAnswerText, OldHub.host);

    sleeper.Sleep(5000);

    EXPECT_EQ(hubLocation.Get(), OldHub);
    EXPECT_EQ(clock.NowMilliseconds(), 5000u);
}

TEST_F(HubFollowingSleeperTest, ClosesTheSearchWhenTheWaitEnds)
{
    sleeper.Sleep(5000);

    EXPECT_FALSE(socket.isOpen);
}

TEST_F(HubFollowingSleeperTest, ClosesTheSearchOnceAHubIsAdopted)
{
    socket.Schedule(1500, HubAnswerText, NewHub.host);

    sleeper.Sleep(5000);

    EXPECT_FALSE(socket.isOpen);
}

TEST_F(HubFollowingSleeperTest, AsksAtOnceAtTheNextWaitEvenWithinASecondOfTheLastRequest)
{
    sleeper.Sleep(300);
    socket.sent.clear();

    sleeper.Sleep(300);

    EXPECT_EQ(socket.sent, std::vector<SentRequest>{RequestAt(400)});
}

TEST_F(HubFollowingSleeperTest, WaitsTheWholeDelayWhenItIsNotAMultipleOfASlice)
{
    sleeper.Sleep(250);

    EXPECT_EQ(clock.NowMilliseconds(), 250u);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
