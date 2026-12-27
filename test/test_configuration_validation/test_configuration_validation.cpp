#include <gtest/gtest.h>

#include <ostream>
#include <string>
#include <vector>
#include "../mocks/ConfigurationFakes.h"
#include "ConfigurationValidation.h"

BuzzerConfiguration WithText(std::string BuzzerConfiguration::*field, const std::string &value)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.*field = value;
    return configuration;
}

struct FieldCase
{
    const char *name;
    BuzzerConfiguration configuration;
    std::vector<ConfigurationField> invalidFields;
};

std::ostream &operator<<(std::ostream &out, const FieldCase &fieldCase)
{
    return out << fieldCase.name;
}

std::string CaseName(const ::testing::TestParamInfo<FieldCase> &info)
{
    return info.param.name;
}

TEST(ConfigurationValidationTest, AConfigurationWithinAllBoundsHasNoInvalidField)
{
    EXPECT_TRUE(InvalidFields(ValidConfiguration()).empty());
}

TEST(ConfigurationValidationTest, ListsEveryFieldOutOfItsBoundsInTheOrderOfTheContract)
{
    const BuzzerConfiguration configuration{"", "short", "", "short", "short"};

    EXPECT_EQ(InvalidFields(configuration),
              (std::vector<ConfigurationField>{ConfigurationField::WifiSsid, ConfigurationField::WifiPassword, ConfigurationField::AccountName,
                                               ConfigurationField::AccountPassword, ConfigurationField::HubFingerprint}));
}

class ConfigurationFieldBoundTest : public ::testing::TestWithParam<FieldCase>
{
};

TEST_P(ConfigurationFieldBoundTest, ListsExactlyTheFieldOutOfItsBounds)
{
    EXPECT_EQ(InvalidFields(GetParam().configuration), GetParam().invalidFields);
}

INSTANTIATE_TEST_SUITE_P(
    WifiSsid,
    ConfigurationFieldBoundTest,
    ::testing::Values(
        FieldCase{"Empty", WithText(&BuzzerConfiguration::wifiSsid, ""), {ConfigurationField::WifiSsid}},
        FieldCase{"OneByte", WithText(&BuzzerConfiguration::wifiSsid, "s"), {}},
        FieldCase{"ThirtyTwoBytes", WithText(&BuzzerConfiguration::wifiSsid, std::string(32, 's')), {}},
        FieldCase{"ThirtyThreeBytes", WithText(&BuzzerConfiguration::wifiSsid, std::string(33, 's')), {ConfigurationField::WifiSsid}}),
    CaseName);

INSTANTIATE_TEST_SUITE_P(
    WifiPassword,
    ConfigurationFieldBoundTest,
    ::testing::Values(
        FieldCase{"SevenBytes", WithText(&BuzzerConfiguration::wifiPassword, std::string(7, 'p')), {ConfigurationField::WifiPassword}},
        FieldCase{"EightBytes", WithText(&BuzzerConfiguration::wifiPassword, std::string(8, 'p')), {}},
        FieldCase{"SixtyThreeBytes", WithText(&BuzzerConfiguration::wifiPassword, std::string(63, 'p')), {}},
        FieldCase{"SixtyFourBytes", WithText(&BuzzerConfiguration::wifiPassword, std::string(64, 'p')), {ConfigurationField::WifiPassword}}),
    CaseName);

INSTANTIATE_TEST_SUITE_P(
    AccountName,
    ConfigurationFieldBoundTest,
    ::testing::Values(
        FieldCase{"Empty", WithText(&BuzzerConfiguration::accountName, ""), {ConfigurationField::AccountName}},
        FieldCase{"OneByte", WithText(&BuzzerConfiguration::accountName, "n"), {}},
        FieldCase{"SixtyFourBytes", WithText(&BuzzerConfiguration::accountName, std::string(64, 'n')), {}},
        FieldCase{"SixtyFiveBytes", WithText(&BuzzerConfiguration::accountName, std::string(65, 'n')), {ConfigurationField::AccountName}}),
    CaseName);

INSTANTIATE_TEST_SUITE_P(
    AccountPassword,
    ConfigurationFieldBoundTest,
    ::testing::Values(
        FieldCase{"ElevenBytes", WithText(&BuzzerConfiguration::accountPassword, std::string(11, 'a')), {ConfigurationField::AccountPassword}},
        FieldCase{"TwelveBytes", WithText(&BuzzerConfiguration::accountPassword, std::string(12, 'a')), {}},
        FieldCase{"SeventyTwoBytes", WithText(&BuzzerConfiguration::accountPassword, std::string(72, 'a')), {}},
        FieldCase{"SeventyThreeBytes", WithText(&BuzzerConfiguration::accountPassword, std::string(73, 'a')), {ConfigurationField::AccountPassword}}),
    CaseName);

// US-FW-025 CA-4 : 64 chiffres hexadécimaux exactement, casse libre ; les caractères refusés sont les voisins de '0'-'9', 'A'-'F' et 'a'-'f'.
INSTANTIATE_TEST_SUITE_P(
    HubFingerprint,
    ConfigurationFieldBoundTest,
    ::testing::Values(
        FieldCase{"Empty", WithText(&BuzzerConfiguration::hubFingerprint, ""), {ConfigurationField::HubFingerprint}},
        FieldCase{"SixtyThreeDigits", WithText(&BuzzerConfiguration::hubFingerprint, std::string(63, 'a')), {ConfigurationField::HubFingerprint}},
        FieldCase{"SixtyFourDigits", WithText(&BuzzerConfiguration::hubFingerprint, std::string(64, 'a')), {}},
        FieldCase{"SixtyFiveDigits", WithText(&BuzzerConfiguration::hubFingerprint, std::string(65, 'a')), {ConfigurationField::HubFingerprint}},
        FieldCase{"EveryLowercaseDigit", WithText(&BuzzerConfiguration::hubFingerprint, std::string(48, '0') + "0123456789abcdef"), {}},
        FieldCase{"EveryUppercaseDigit", WithText(&BuzzerConfiguration::hubFingerprint, std::string(48, '0') + "0123456789ABCDEF"), {}},
        FieldCase{"LowercaseG", WithText(&BuzzerConfiguration::hubFingerprint, std::string(63, 'a') + "g"), {ConfigurationField::HubFingerprint}},
        FieldCase{"UppercaseG", WithText(&BuzzerConfiguration::hubFingerprint, "G" + std::string(63, 'a')), {ConfigurationField::HubFingerprint}},
        FieldCase{"Colon", WithText(&BuzzerConfiguration::hubFingerprint, std::string(32, 'a') + ":" + std::string(31, 'a')), {ConfigurationField::HubFingerprint}},
        FieldCase{"NullByte", WithText(&BuzzerConfiguration::hubFingerprint, std::string(63, 'a') + std::string(1, '\0')), {ConfigurationField::HubFingerprint}}),
    CaseName);

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
