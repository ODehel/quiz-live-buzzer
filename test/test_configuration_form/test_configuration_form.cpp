#include <gtest/gtest.h>

#include <ostream>
#include <string>
#include "ConfigurationForm.h"

struct EncodedValue
{
    const char *name;
    std::string encoded;
    std::string decoded;
};

std::ostream &operator<<(std::ostream &out, const EncodedValue &encodedValue)
{
    return out << encodedValue.name;
}

class EncodedValueTest : public ::testing::TestWithParam<EncodedValue>
{
};

// `application/x-www-form-urlencoded` : « + » est une espace, « %XX » un octet en hexadécimal, majuscules ou minuscules.
TEST_P(EncodedValueTest, IsDecodedByteForByte)
{
    EXPECT_EQ(DecodedForm("wifiSsid=" + GetParam().encoded).wifiSsid, GetParam().decoded);
}

INSTANTIATE_TEST_SUITE_P(ConfigurationFormTest,
                         EncodedValueTest,
                         ::testing::Values(EncodedValue{"PlusIsASpace", "Ma+maison", "Ma maison"},
                                           EncodedValue{"UppercaseHexadecimal", "caf%C3%A9", "caf\xC3\xA9"},
                                           EncodedValue{"LowercaseHexadecimal", "caf%c3%a9", "caf\xC3\xA9"},
                                           EncodedValue{"EncodedAmpersandEqualsPlusAndPercent", "a%26b%3Dc%2Bd%25e", "a&b=c+d%e"},
                                           EncodedValue{"EncodedNullByte", "a%00b", std::string("a\0b", 3)},
                                           EncodedValue{"EveryHexadecimalDigit", "%01%23%45%67%89%AB%CD%EF%ab%cd%ef",
                                                        "\x01\x23\x45\x67\x89\xAB\xCD\xEF\xab\xcd\xef"}),
                         [](const ::testing::TestParamInfo<EncodedValue> &info)
                         { return std::string(info.param.name); });

class MalformedPercentTest : public ::testing::TestWithParam<EncodedValue>
{
};

// Un « % » qui n'est pas suivi de deux chiffres hexadécimaux est gardé tel quel, avec ce qui le suit : ni refus, ni octet inventé.
TEST_P(MalformedPercentTest, IsKeptAsTyped)
{
    EXPECT_EQ(DecodedForm("wifiSsid=" + GetParam().encoded).wifiSsid, GetParam().decoded);
}

INSTANTIATE_TEST_SUITE_P(ConfigurationFormTest,
                         MalformedPercentTest,
                         ::testing::Values(EncodedValue{"Alone", "%", "%"}, EncodedValue{"AtTheEnd", "abc%", "abc%"},
                                           EncodedValue{"OneDigitAtTheEnd", "abc%4", "abc%4"}, EncodedValue{"FirstNotHexadecimal", "%G1x", "%G1x"},
                                           EncodedValue{"SecondNotHexadecimal", "%4Gx", "%4Gx"}, EncodedValue{"PercentThenValidPair", "%%41", "%A"}),
                         [](const ::testing::TestParamInfo<EncodedValue> &info)
                         { return std::string(info.param.name); });

TEST(ConfigurationFormTest, ATwiceSentFieldKeepsItsLastValue)
{
    EXPECT_EQ(DecodedForm("wifiSsid=first&hubHost=hub&wifiSsid=last").wifiSsid, "last");
}

TEST(ConfigurationFormTest, AValueKeepsItsEqualsSigns)
{
    EXPECT_EQ(DecodedForm("hubHost=a=b=c").hubHost, "a=b=c");
}

TEST(ConfigurationFormTest, AFieldWithoutEqualsSignIsEmpty)
{
    EXPECT_EQ(DecodedForm("wifiSsid=Maison&wifiSsid").wifiSsid, "");
}

// Les noms sont comparés tels qu'envoyés : un navigateur n'encode pas les six noms de la page, qui sont en ASCII sans signe.
TEST(ConfigurationFormTest, AnEncodedFieldNameIsUnknown)
{
    EXPECT_EQ(DecodedForm("wifi%53sid=Maison").wifiSsid, "");
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
