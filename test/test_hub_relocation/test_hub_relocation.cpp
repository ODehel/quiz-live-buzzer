#include <gtest/gtest.h>

#include <string>
#include <vector>
#include "../mocks/ConfigurationFakes.h"
#include "../mocks/DiscoveryFakes.h"
#include "../mocks/LoginFakes.h"
#include "ConnectionEventListener.h"
#include "ConnectionOpener.h"
#include "HubAddress.h"
#include "HubLocation.h"
#include "HubRelocation.h"
#include "HubSearch.h"
#include "SessionPoller.h"

const HubAddress OldHub{"192.168.0.12", 3000};
const HubAddress NewHub{"192.168.0.57", 3000};

// La tâche du login lit l'adresse pendant que `loop()` peut la changer : l'une attend l'autre, l'hôte et le port vont toujours ensemble.
TEST(HubLocationTest, GivesTheAddressWrittenByTheTaskThatHeldTheLock)
{
    FakeTaskLock lock;
    HubLocation hubLocation{lock};
    hubLocation.Set(OldHub);
    lock.beforeLock = [&hubLocation] { hubLocation.Set(NewHub); };

    const HubAddress hub = hubLocation.Get();

    EXPECT_EQ(hub, NewHub);
}

TEST(HubLocationTest, KeepsTheAddressReadWhenAnotherTaskWritesRightAfter)
{
    FakeTaskLock lock;
    HubLocation hubLocation{lock};
    hubLocation.Set(OldHub);
    lock.afterUnlock = [&hubLocation] { hubLocation.Set(NewHub); };

    const HubAddress hub = hubLocation.Get();

    EXPECT_EQ(hub, OldHub);
    EXPECT_EQ(hubLocation.Get(), NewHub);
}

// Le WebSocket, réduit aux adresses vers lesquelles il a été ouvert.
class RecordingConnectionOpener : public ConnectionOpener
{
private:
    const HubLocation &hubLocation;

public:
    std::vector<HubAddress> openedTowards;

    explicit RecordingConnectionOpener(const HubLocation &hubLocation) : hubLocation(hubLocation)
    {
    }

    void SetReconnectInterval(unsigned long) override
    {
    }

    void SetHeartbeat(const HeartbeatSettings &) override
    {
    }

    void Open() override
    {
        openedTowards.push_back(hubLocation.Get());
    }
};

// Le gestionnaire de connexion qui suit, réduit à ce qu'il reçoit, dans l'ordre.
class RecordingConnection : public ConnectionEventListener, public SessionPoller
{
public:
    std::vector<std::string> received;

    void OnConnectionEstablished() override
    {
        received.push_back("established");
    }

    void OnConnectionLost() override
    {
        received.push_back("lost");
    }

    void OnMessageReceived(const std::string &message) override
    {
        received.push_back(message);
    }

    void PollSession() override
    {
        received.push_back("poll");
    }
};

// US-FW-023 CA-8, US-FW-006 CA-13 : un buzzer connecté à l'ancienne adresse du hub.
class HubRelocationTest : public ::testing::Test
{
protected:
    FakeClock clock;
    FakeDiscoverySocket socket{clock};
    HubSearch hubSearch{socket, clock};
    FakeTaskLock lock;
    HubLocation hubLocation{lock};
    RecordingConnectionOpener connectionOpener{hubLocation};
    RecordingConnection connection;
    HubRelocation hubRelocation{connection, connection, hubSearch, hubLocation, connectionOpener};

    void SetUp() override
    {
        hubLocation.Set(OldHub);
    }

    // Les tours de `loop()` jusqu'à l'instant donné compris, un toutes les 100 ms.
    void RunUntil(unsigned long end)
    {
        hubRelocation.PollSession();
        while (clock.NowMilliseconds() < end)
        {
            clock.Advance(100);
            hubRelocation.PollSession();
        }
    }
};

TEST_F(HubRelocationTest, ReconnectsAtOnceToTheHubThatAnswersFromAnotherAddress)
{
    socket.Schedule(300, HubAnswerText, NewHub.host);

    hubRelocation.OnConnectionLost();
    RunUntil(300);

    EXPECT_EQ(connectionOpener.openedTowards, std::vector<HubAddress>{NewHub});
}

// Le hub est resté où il était : la connexion en cours d'essai n'est pas abandonnée.
TEST_F(HubRelocationTest, LeavesTheConnectionAloneWhenTheHubAnswersFromTheSameAddress)
{
    socket.Schedule(300, HubAnswerText, OldHub.host);

    hubRelocation.OnConnectionLost();
    RunUntil(300);

    EXPECT_TRUE(connectionOpener.openedTowards.empty());
}

TEST_F(HubRelocationTest, AsksNothingBeforeALoss)
{
    RunUntil(3000);

    EXPECT_EQ(socket.openCount, 0);
}

TEST_F(HubRelocationTest, StopsAskingOnceAConnectionIsEstablished)
{
    hubRelocation.OnConnectionLost();
    RunUntil(1500);
    hubRelocation.OnConnectionEstablished();
    RunUntil(5000);

    EXPECT_EQ(socket.sent, (std::vector<SentRequest>{RequestAt(0), RequestAt(1000)}));
    EXPECT_FALSE(socket.isOpen);
}

// La recherche s'ajoute au gestionnaire de connexion : il reçoit tout, la perte et les tours compris.
TEST_F(HubRelocationTest, PassesEveryEventOnToTheConnection)
{
    hubRelocation.OnConnectionLost();
    hubRelocation.PollSession();
    hubRelocation.OnConnectionEstablished();
    hubRelocation.OnMessageReceived("message");
    hubRelocation.PollSession();

    EXPECT_EQ(connection.received, (std::vector<std::string>{"lost", "poll", "established", "message", "poll"}));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
