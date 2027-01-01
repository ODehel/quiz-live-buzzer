#include <gtest/gtest.h>

#include <cstddef>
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

TEST(HubLocationTest, GivesTheNewAddressToTheTaskThatWaitedForTheWrite)
{
    FakeTaskLock lock;
    HubLocation hubLocation{lock};
    hubLocation.Set(OldHub);
    HubAddress readByTheOtherTask;
    lock.afterUnlock = [&] { readByTheOtherTask = hubLocation.Get(); };

    hubLocation.Set(NewHub);

    EXPECT_EQ(readByTheOtherTask, NewHub);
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
    HubRelocation hubRelocation{connection, connection, hubSearch, hubLocation, connectionOpener, clock};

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

// La première connexion du démarrage : aucune recherche n'a eu lieu ici, il n'y a rien à fermer.
TEST_F(HubRelocationTest, ClosesNothingWhenNoSearchWasStarted)
{
    hubRelocation.OnConnectionEstablished();

    EXPECT_EQ(socket.closeCount, 0);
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

// Chaque coupure est une nouvelle recherche : la demande part aussitôt, même moins d'une seconde après la dernière, et le hub est suivi aussi souvent qu'il bouge.
TEST_F(HubRelocationTest, FollowsTheHubAgainAtTheNextLoss)
{
    socket.Schedule(100, HubAnswerText, NewHub.host);
    hubRelocation.OnConnectionLost();
    RunUntil(200);
    hubRelocation.OnConnectionEstablished();
    clock.SetNow(60000);
    hubRelocation.OnConnectionLost();
    RunUntil(60000);
    hubRelocation.OnConnectionEstablished();
    socket.Schedule(60300, HubAnswerText, OldHub.host);

    hubRelocation.OnConnectionLost();
    clock.SetNow(60200);
    RunUntil(60300);

    EXPECT_EQ(socket.sent, (std::vector<SentRequest>{RequestAt(0), RequestAt(60000), RequestAt(60200)}));
    EXPECT_EQ(connectionOpener.openedTowards, (std::vector<HubAddress>{NewHub, OldHub}));
}

// Deux machines répondent (un second hub sur le réseau) : chaque adresse adoptée a 15 s pour aboutir, sinon la réponse de l'autre couperait sans fin la connexion en train de s'ouvrir.
TEST_F(HubRelocationTest, LeavesFifteenSecondsToAnAdoptedAddressBeforeMovingAgain)
{
    socket.Schedule(100, HubAnswerText, NewHub.host);
    socket.Schedule(1100, HubAnswerText, OldHub.host);
    socket.Schedule(15000, HubAnswerText, OldHub.host);
    socket.Schedule(15100, HubAnswerText, OldHub.host);

    hubRelocation.OnConnectionLost();
    RunUntil(15000);
    EXPECT_EQ(connectionOpener.openedTowards, std::vector<HubAddress>{NewHub});
    RunUntil(15100);

    EXPECT_EQ(connectionOpener.openedTowards, (std::vector<HubAddress>{NewHub, OldHub}));
}

// Le même PC, un autre port : c'est aussi un hub qui a bougé.
TEST_F(HubRelocationTest, FollowsTheHubToAnotherPort)
{
    socket.Schedule(100, R"({"service":"buzzolive-hub","port":3100})", OldHub.host);

    hubRelocation.OnConnectionLost();
    RunUntil(100);

    EXPECT_EQ(connectionOpener.openedTowards, (std::vector<HubAddress>{HubAddress{OldHub.host, 3100}}));
}

// Une session qui note combien de demandes étaient parties quand son tour est venu.
class RequestCountingSession : public SessionPoller
{
private:
    const FakeDiscoverySocket &socket;

public:
    size_t requestsBeforeItsTurn = 0;

    explicit RequestCountingSession(const FakeDiscoverySocket &socket) : socket(socket)
    {
    }

    void PollSession() override
    {
        requestsBeforeItsTurn = socket.sent.size();
    }
};

// US-FW-006 CA-10 : la session peut arrêter le réseau (login refusé) ; la demande part avant elle, jamais après.
TEST_F(HubRelocationTest, AsksBeforeTheTurnOfTheSession)
{
    RequestCountingSession session{socket};
    HubRelocation relocationOfTheSession{connection, session, hubSearch, hubLocation, connectionOpener, clock};

    relocationOfTheSession.OnConnectionLost();
    relocationOfTheSession.PollSession();

    EXPECT_EQ(session.requestsBeforeItsTurn, 1u);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
