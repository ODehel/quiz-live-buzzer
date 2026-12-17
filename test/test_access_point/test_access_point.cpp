#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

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

// Rend les nombres donnés, dans l'ordre, puis recommence.
class SequenceRandomSource : public RandomSource
{
private:
    std::vector<uint32_t> values;
    size_t next = 0;

public:
    explicit SequenceRandomSource(std::vector<uint32_t> values) : values(std::move(values))
    {
    }

    uint32_t Next() override
    {
        const uint32_t value = values[next];
        next = (next + 1) % values.size();
        return value;
    }
};

// US-FW-022 CA-12 : 12 caractères, chacun tiré dans « a-z » puis « 2-9 ».
TEST(AccessPointPasswordTest, DrawsTwelveCharactersFromTheAlphabet)
{
    SequenceRandomSource random{{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}};

    EXPECT_EQ(AccessPointPassword(random), "abcdefghijkl");
}

// Après les 26 lettres, les chiffres de 2 à 9 : ni 0 ni 1, que l'on confond avec « o » et « l ».
TEST(AccessPointPasswordTest, EndsTheAlphabetWithTheDigitsFromTwoToNine)
{
    SequenceRandomSource random{{22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33}};

    EXPECT_EQ(AccessPointPassword(random), "wxyz23456789");
}

// Tout nombre sur 32 bits donne un caractère de l'alphabet : 34 revient à « a », 2³² − 1 à « r » (reste 17).
TEST(AccessPointPasswordTest, WrapsAnyNumberAroundTheAlphabet)
{
    SequenceRandomSource random{{34, 35, 4294967295u, 0, 0, 0, 0, 0, 0, 0, 0, 0}};

    EXPECT_EQ(AccessPointPassword(random), "abraaaaaaaaa");
}

// US-FW-022 CA-12 : la chaîne du QR de D6 fait rejoindre le point d'accès WPA2 ; 44 octets pour un nom de 14 et un mot de passe de 12 caractères.
TEST(AccessPointQrTextTest, JoinsTheWpaAccessPointByItsNameAndPassword)
{
    const std::string qrText = AccessPointQrText("BuzzOLive-7A3F", "k7mq2xw9rt4p");

    EXPECT_EQ(qrText, "WIFI:T:WPA;S:BuzzOLive-7A3F;P:k7mq2xw9rt4p;;");
    EXPECT_EQ(qrText.size(), 44u);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
