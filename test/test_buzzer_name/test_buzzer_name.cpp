#include <gtest/gtest.h>

#include "BuzzerName.h"

// US-FW-024 CA-1 : le nom porte les 4 derniers chiffres hexadécimaux de l'adresse MAC, en majuscules.
TEST(BuzzerNameTest, EndsWithTheLastFourHexadecimalDigitsOfTheMacInUpperCase)
{
    EXPECT_EQ(BuzzerName(MacAddress{0x24, 0x6f, 0x28, 0x01, 0x7a, 0x3f}), "BuzzOLive-7A3F");
}

// Chaque octet compte deux chiffres, même sous 0x10 : le nom fait toujours 14 caractères.
TEST(BuzzerNameTest, KeepsTheLeadingZeroOfEachByte)
{
    EXPECT_EQ(BuzzerName(MacAddress{0xff, 0xff, 0xff, 0xff, 0x0a, 0x05}), "BuzzOLive-0A05");
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
