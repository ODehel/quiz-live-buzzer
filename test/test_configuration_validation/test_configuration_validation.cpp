#include <gtest/gtest.h>

#include <ostream>
#include <string>
#include <vector>
#include "ConfigurationValidation.h"

BuzzerConfiguration ValidConfiguration()
{
    return BuzzerConfiguration{"Maison", "wifi-secret", "192.168.1.183", 3000, "quiz_buzzer_01", "account-secret"};
}

BuzzerConfiguration WithText(std::string BuzzerConfiguration::*field, const std::string &value)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.*field = value;
    return configuration;
}

BuzzerConfiguration WithHubPort(int port)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.hubPort = port;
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

TEST(ConfigurationValidationTest, ListsEveryFieldOutOfItsBoundsInThePageOrder)
{
    const BuzzerConfiguration configuration{"", "short", "", 0, "", "short"};

    EXPECT_EQ(InvalidFields(configuration),
              (std::vector<ConfigurationField>{ConfigurationField::WifiSsid, ConfigurationField::WifiPassword, ConfigurationField::HubHost,
                                               ConfigurationField::HubPort, ConfigurationField::AccountName, ConfigurationField::AccountPassword}));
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
    HubHost,
    ConfigurationFieldBoundTest,
    ::testing::Values(
        FieldCase{"Empty", WithText(&BuzzerConfiguration::hubHost, ""), {ConfigurationField::HubHost}},
        FieldCase{"OneByte", WithText(&BuzzerConfiguration::hubHost, "h"), {}},
        FieldCase{"TwoHundredFiftyThreeBytes", WithText(&BuzzerConfiguration::hubHost, std::string(253, 'h')), {}},
        FieldCase{"TwoHundredFiftyFourBytes", WithText(&BuzzerConfiguration::hubHost, std::string(254, 'h')), {ConfigurationField::HubHost}},
        FieldCase{"WithASpace", WithText(&BuzzerConfiguration::hubHost, "hub host"), {ConfigurationField::HubHost}},
        FieldCase{"EndingWithASpace", WithText(&BuzzerConfiguration::hubHost, "192.168.1.183 "), {ConfigurationField::HubHost}},
        FieldCase{"WithATabulation", WithText(&BuzzerConfiguration::hubHost, "hub\thost"), {}},
        FieldCase{"WithAControlCharacter", WithText(&BuzzerConfiguration::hubHost, "hub\x01host"), {}}),
    CaseName);

INSTANTIATE_TEST_SUITE_P(
    HubPort,
    ConfigurationFieldBoundTest,
    ::testing::Values(
        FieldCase{"Zero", WithHubPort(0), {ConfigurationField::HubPort}},
        FieldCase{"One", WithHubPort(1), {}},
        FieldCase{"SixtyFiveThousandFiveHundredThirtyFive", WithHubPort(65535), {}},
        FieldCase{"SixtyFiveThousandFiveHundredThirtySix", WithHubPort(65536), {ConfigurationField::HubPort}}),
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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
