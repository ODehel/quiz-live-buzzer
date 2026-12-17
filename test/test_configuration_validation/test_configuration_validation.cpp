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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
