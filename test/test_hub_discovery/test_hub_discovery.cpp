#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>
#include "../mocks/LoginFakes.h"
#include "../mocks/StationFakes.h"
#include "DiscoverySocket.h"
#include "HubAddress.h"
#include "HubAnswer.h"
#include "HubDiscovery.h"
#include "InitScreenDisplay.h"
#include "PairingScreenDisplay.h"
#include "ScreenPresenter.h"
#include "StationConnection.h"

namespace
{
const std::string HubAnswerText = R"({"service":"buzzolive-hub","port":3000})";

// Un paquet lu, nommé pour le rapport des tests.
struct Packet
{
    const char *name;
    std::string content;
};

std::ostream &operator<<(std::ostream &out, const Packet &packet)
{
    return out << packet.name;
}

std::string PacketName(const ::testing::TestParamInfo<Packet> &info)
{
    return info.param.name;
}

// La réponse du hub complétée d'espaces, permises autour de l'objet, jusqu'à `size` octets.
std::string AnswerOf(size_t size)
{
    return HubAnswerText + std::string(size - HubAnswerText.size(), ' ');
}
}

// US-FW-023 CA-3 : l'adresse du hub est celle qui a envoyé la réponse, le port celui que la réponse donne.
TEST(HubAnswerTest, GivesTheSourceAddressAndTheAnsweredPort)
{
    const std::optional<HubAddress> hub = HubAddressIn({HubAnswerText, "192.168.0.12"});

    ASSERT_TRUE(hub.has_value());
    EXPECT_EQ(hub->host, "192.168.0.12");
    EXPECT_EQ(hub->port, 3000);
}

class ValidAnswerTest : public ::testing::TestWithParam<Packet>
{
};

TEST_P(ValidAnswerTest, GivesAHub)
{
    EXPECT_TRUE(HubAddressIn({GetParam().content, "192.168.0.12"}).has_value());
}

INSTANTIATE_TEST_SUITE_P(HubAnswerTest, ValidAnswerTest,
                         ::testing::Values(Packet{"PortOne", R"({"service":"buzzolive-hub","port":1})"},
                                           Packet{"Port65535", R"({"service":"buzzolive-hub","port":65535})"},
                                           Packet{"UnknownKeyIgnored", R"({"service":"buzzolive-hub","version":"1","port":3000})"},
                                           Packet{"JsonBlanksAround", " \t\r\n" + HubAnswerText + "\r\n\t "},
                                           Packet{"OneHundredTwentyEightBytes", AnswerOf(128)}),
                         PacketName);

class InvalidAnswerTest : public ::testing::TestWithParam<Packet>
{
};

// US-FW-023 CA-4.
TEST_P(InvalidAnswerTest, GivesNoHub)
{
    EXPECT_FALSE(HubAddressIn({GetParam().content, "192.168.0.12"}).has_value());
}

INSTANTIATE_TEST_SUITE_P(HubAnswerTest, InvalidAnswerTest,
                         ::testing::Values(Packet{"Empty", ""}, Packet{"NotJson", "BUZZOLIVE?HUB"},
                                           Packet{"CutShort", R"({"service":"buzzolive-hub","port":3000)"},
                                           Packet{"Array", R"(["buzzolive-hub",3000])"},
                                           Packet{"OtherService", R"({"service":"other-hub","port":3000})"},
                                           Packet{"ServiceWithAnotherCase", R"({"service":"BuzzOLive-Hub","port":3000})"},
                                           Packet{"ServiceMissing", R"({"port":3000})"},
                                           Packet{"PortMissing", R"({"service":"buzzolive-hub"})"},
                                           Packet{"PortAsText", R"({"service":"buzzolive-hub","port":"3000"})"},
                                           Packet{"PortWithDecimals", R"({"service":"buzzolive-hub","port":3000.0})"},
                                           Packet{"PortZero", R"({"service":"buzzolive-hub","port":0})"},
                                           Packet{"PortNegative", R"({"service":"buzzolive-hub","port":-1})"},
                                           Packet{"Port65536", R"({"service":"buzzolive-hub","port":65536})"},
                                           Packet{"PortBeyond32Bits", R"({"service":"buzzolive-hub","port":4294970296})"},
                                           Packet{"SecondObject", HubAnswerText + "{}"}, Packet{"TextAfterTheObject", HubAnswerText + "\nx"},
                                           Packet{"NullByteAfterTheObject", HubAnswerText + std::string(1, '\0')},
                                           Packet{"OneHundredTwentyNineBytes", AnswerOf(129)}),
                         PacketName);

namespace
{
// Une demande diffusée : quand, quoi, vers quel port.
struct SentRequest
{
    unsigned long at;
    std::string content;
    uint16_t port;

    bool operator==(const SentRequest &other) const
    {
        return at == other.at && content == other.content && port == other.port;
    }
};

// La demande du buzzer, diffusée à l'instant donné (US-FW-023 CA-1).
SentRequest RequestAt(unsigned long at)
{
    return {at, "BUZZOLIVE?HUB", 47000};
}

// La socket de la recherche, sur l'horloge du test : un paquet programmé est lu une fois son instant passé, dans l'ordre. Rien ne part ni n'arrive socket fermée.
class FakeDiscoverySocket : public DiscoverySocket
{
private:
    FakeClock &clock;
    std::vector<std::pair<unsigned long, Datagram>> scheduled;

public:
    bool isOpen = false;
    int openCount = 0;
    std::vector<SentRequest> sent;

    explicit FakeDiscoverySocket(FakeClock &clock) : clock(clock)
    {
    }

    void Schedule(unsigned long at, const std::string &content, const std::string &sourceAddress)
    {
        scheduled.push_back({at, {content, sourceAddress}});
    }

    void Open() override
    {
        isOpen = true;
        ++openCount;
    }

    void Broadcast(const std::string &content, uint16_t port) override
    {
        if (isOpen)
            sent.push_back({clock.NowMilliseconds(), content, port});
    }

    std::optional<Datagram> Receive() override
    {
        if (!isOpen || scheduled.empty() || scheduled.front().first > clock.NowMilliseconds())
            return std::nullopt;
        const Datagram datagram = scheduled.front().second;
        scheduled.erase(scheduled.begin());
        return datagram;
    }

    void Close() override
    {
        isOpen = false;
    }
};
}

class HubDiscoveryTest : public ::testing::Test
{
protected:
    FakeClock clock;
    ClockAdvancingSleeper sleeper{clock};
    FakeWifiStation wifi{clock, 0};
    TimedScreen screen{clock};
    const std::string buzzerName = "BuzzOLive-7A3F";
    InitScreenDisplay initScreenDisplay{screen};
    PairingScreenDisplay pairingScreenDisplay{screen, buzzerName};
    StationConnection stationConnection{wifi, initScreenDisplay, pairingScreenDisplay, clock, sleeper};
    FakeDiscoverySocket socket{clock};
    HubDiscovery hubDiscovery{socket, stationConnection, clock, sleeper};
};

// US-FW-023 CA-1 : une socket ouverte, puis la demande diffusée aussitôt.
TEST_F(HubDiscoveryTest, AsksTheWholeNetworkForTheHubAtOnce)
{
    socket.Schedule(100, HubAnswerText, "192.168.0.12");

    hubDiscovery.Find();

    EXPECT_EQ(socket.sent, std::vector<SentRequest>{RequestAt(0)});
}

TEST_F(HubDiscoveryTest, GivesTheAddressOfTheHubThatAnswers)
{
    socket.Schedule(100, HubAnswerText, "192.168.0.12");

    const HubAddress hub = hubDiscovery.Find();

    EXPECT_EQ(hub.host, "192.168.0.12");
    EXPECT_EQ(hub.port, 3000);
}

// US-FW-023 CA-2 et CA-7 : une demande par seconde, sans fin, par la même socket ; ici le hub ne répond qu'après 3,9 s.
TEST_F(HubDiscoveryTest, AsksAgainEverySecondUntilTheHubAnswers)
{
    socket.Schedule(3900, HubAnswerText, "192.168.0.12");

    hubDiscovery.Find();

    EXPECT_EQ(socket.sent, (std::vector<SentRequest>{RequestAt(0), RequestAt(1000), RequestAt(2000), RequestAt(3000)}));
    EXPECT_EQ(socket.openCount, 1);
}

// US-FW-023 CA-4 : un paquet invalide n'arrête ni la recherche ni les demandes.
TEST_F(HubDiscoveryTest, IgnoresAnInvalidAnswer)
{
    socket.Schedule(100, R"({"service":"other-hub","port":3000})", "192.168.0.66");
    socket.Schedule(1500, HubAnswerText, "192.168.0.12");

    const HubAddress hub = hubDiscovery.Find();

    EXPECT_EQ(hub.host, "192.168.0.12");
    EXPECT_EQ(socket.sent, (std::vector<SentRequest>{RequestAt(0), RequestAt(1000)}));
}

// Un paquet invalide lu juste avant la réponse ne la retarde pas : tous les paquets arrivés sont lus au même tour.
TEST_F(HubDiscoveryTest, ReadsTheAnswerBehindAnInvalidPacketInTheSameTurn)
{
    socket.Schedule(100, "BUZZOLIVE?HUB", "192.168.0.66");
    socket.Schedule(100, HubAnswerText, "192.168.0.12");

    hubDiscovery.Find();

    EXPECT_EQ(clock.NowMilliseconds(), 100u);
}

// US-FW-023 CA-5.
TEST_F(HubDiscoveryTest, KeepsTheFirstOfTwoValidAnswers)
{
    socket.Schedule(100, HubAnswerText, "192.168.0.12");
    socket.Schedule(100, R"({"service":"buzzolive-hub","port":4000})", "192.168.0.13");

    const HubAddress hub = hubDiscovery.Find();

    EXPECT_EQ(hub.host, "192.168.0.12");
    EXPECT_EQ(hub.port, 3000);
}

TEST_F(HubDiscoveryTest, ClosesTheSocketOnceTheHubIsFound)
{
    socket.Schedule(100, HubAnswerText, "192.168.0.12");

    hubDiscovery.Find();

    EXPECT_FALSE(socket.isOpen);
}

// US-FW-023 CA-7 : le Wi-Fi perdu de 1,5 s à 10 s ; aucune demande pendant ce temps, puis la recherche reprend, l'écran d'init restant affiché.
TEST_F(HubDiscoveryTest, WaitsForALostWifiThenAsksAgain)
{
    stationConnection.Join("Maison", "wifi-secret");
    wifi.dropsAt = 1500;
    wifi.returnsAt = 10000;
    socket.Schedule(10500, HubAnswerText, "192.168.0.12");

    hubDiscovery.Find();

    EXPECT_EQ(socket.sent, (std::vector<SentRequest>{RequestAt(0), RequestAt(1000), RequestAt(10000)}));
    EXPECT_TRUE(screen.shown.empty());
}

// US-FW-023 CA-7, US-FW-024 CA-8 : perdu plus de 30 s, l'écran d'appairage, puis l'init au retour du Wi-Fi.
TEST_F(HubDiscoveryTest, ShowsThePairingScreenWhenTheWifiIsLostForThirtySeconds)
{
    stationConnection.Join("Maison", "wifi-secret");
    wifi.dropsAt = 1500;
    wifi.returnsAt = 40000;
    socket.Schedule(40500, HubAnswerText, "192.168.0.12");

    hubDiscovery.Find();

    EXPECT_EQ(screen.shown, (std::vector<ShownScreen>{{31500, ScreenPresenter{}.ScreenForPairing(buzzerName)}, {40000, ScreenPresenter{}.ScreenForInit()}}));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
