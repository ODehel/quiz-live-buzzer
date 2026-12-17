#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include "../mocks/ConfigurationFakes.h"
#include "ConfigurationPage.h"
#include "ConfigurationStore.h"

using ::testing::HasSubstr;
using ::testing::Not;

class ConfigurationPageTest : public ::testing::Test
{
protected:
    FakeConfigurationStorage storage;
    ConfigurationStore store{storage};
    ConfigurationPage page{store};
};

TEST_F(ConfigurationPageTest, WithoutASavedConfigurationShowsSixEmptyFieldsAndPort3000)
{
    const PageResponse response = page.Get();

    EXPECT_EQ(response.status, 200);
    EXPECT_THAT(response.html, HasSubstr("<input type=\"text\" id=\"wifiSsid\" name=\"wifiSsid\" value=\"\">"));
    EXPECT_THAT(response.html, HasSubstr("<input type=\"password\" id=\"wifiPassword\" name=\"wifiPassword\">"));
    EXPECT_THAT(response.html, HasSubstr("<input type=\"text\" id=\"hubHost\" name=\"hubHost\" value=\"\">"));
    EXPECT_THAT(response.html, HasSubstr("<input type=\"text\" id=\"hubPort\" name=\"hubPort\" value=\"3000\">"));
    EXPECT_THAT(response.html, HasSubstr("<input type=\"text\" id=\"accountName\" name=\"accountName\" value=\"\">"));
    EXPECT_THAT(response.html, HasSubstr("<input type=\"password\" id=\"accountPassword\" name=\"accountPassword\">"));
    EXPECT_THAT(response.html, HasSubstr("<form method=\"post\" action=\"/\">"));
    EXPECT_THAT(response.html, Not(HasSubstr("<script")));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
