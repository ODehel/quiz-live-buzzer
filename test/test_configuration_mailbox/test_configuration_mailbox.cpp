#include <gtest/gtest.h>

#include <optional>
#include <string>
#include "ConfigurationMailbox.h"

class ConfigurationMailboxTest : public ::testing::Test
{
protected:
    ConfigurationMailbox mailbox;
};

TEST_F(ConfigurationMailboxTest, GivesTheDepositedWrite)
{
    mailbox.Deposit(R"({"wifiSsid":"Maison"})");

    EXPECT_EQ(mailbox.Take(), std::optional<std::string>(R"({"wifiSsid":"Maison"})"));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
