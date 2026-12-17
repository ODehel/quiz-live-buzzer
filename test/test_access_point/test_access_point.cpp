#include <gtest/gtest.h>

#include "AccessPointCredentials.h"

// US-FW-022 CA-12 : le point d'accès porte les 4 derniers chiffres hexadécimaux de l'adresse MAC, en majuscules.
TEST(AccessPointNameTest, EndsWithTheLastFourHexadecimalDigitsOfTheMacInUpperCase)
{
    EXPECT_EQ(AccessPointName(MacAddress{0x24, 0x6f, 0x28, 0x01, 0x7a, 0x3f}), "BuzzOLive-7A3F");
}

// Chaque octet compte deux chiffres, même sous 0x10 : le nom fait toujours 14 caractères.
TEST(AccessPointNameTest, KeepsTheLeadingZeroOfEachByte)
{
    EXPECT_EQ(AccessPointName(MacAddress{0xff, 0xff, 0xff, 0xff, 0x0a, 0x05}), "BuzzOLive-0A05");
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
