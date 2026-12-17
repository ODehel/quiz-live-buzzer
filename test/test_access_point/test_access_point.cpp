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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
