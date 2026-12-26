#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <ostream>
#include <string>
#include "DiscoverySocket.h"
#include "HubAddress.h"
#include "HubAnswer.h"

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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
