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

// Une écriture n'est traitée qu'une fois (US-FW-024 CA-11).
TEST_F(ConfigurationMailboxTest, IsEmptyOnceTheWriteIsTaken)
{
    mailbox.Deposit(R"({"wifiSsid":"Maison"})");
    mailbox.Take();

    EXPECT_EQ(mailbox.Take(), std::nullopt);
}

// Une seule écriture à la fois : la dernière déposée remplace celle qui n'a pas encore été prise (US-FW-024 CA-11).
TEST_F(ConfigurationMailboxTest, KeepsTheLastWriteDepositedBeforeItIsTaken)
{
    mailbox.Deposit(R"({"wifiSsid":"Maison"})");
    mailbox.Deposit(R"({"wifiSsid":"Bureau"})");

    EXPECT_EQ(mailbox.Take(), std::optional<std::string>(R"({"wifiSsid":"Bureau"})"));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
