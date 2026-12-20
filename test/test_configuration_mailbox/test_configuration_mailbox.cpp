#include <gtest/gtest.h>

#include <optional>
#include <string>
#include "ConfigurationMailbox.h"
#include "../mocks/ConfigurationFakes.h"

class ConfigurationMailboxTest : public ::testing::Test
{
protected:
    FakeTaskLock lock;
    ConfigurationMailbox mailbox{lock};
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

// Le dépôt est fait sous le verrou : la tâche principale, qui attendait le verrou, trouve l'écriture dès qu'il est rendu.
TEST_F(ConfigurationMailboxTest, HoldsTheWriteOnceTheDepositReleasesTheLock)
{
    std::optional<std::string> takenByTheMainTask;
    lock.afterUnlock = [this, &takenByTheMainTask]() { takenByTheMainTask = mailbox.Take(); };

    mailbox.Deposit(R"({"wifiSsid":"Maison"})");

    EXPECT_EQ(takenByTheMainTask, std::optional<std::string>(R"({"wifiSsid":"Maison"})"));
}

// La prise est faite sous le verrou : une écriture que la tâche Bluetooth dépose dès que le verrou est rendu n'est pas perdue.
TEST_F(ConfigurationMailboxTest, KeepsAWriteDepositedRightAfterTheTake)
{
    mailbox.Deposit(R"({"wifiSsid":"Maison"})");
    lock.afterUnlock = [this]() { mailbox.Deposit(R"({"wifiSsid":"Bureau"})"); };

    mailbox.Take();

    EXPECT_EQ(mailbox.Take(), std::optional<std::string>(R"({"wifiSsid":"Bureau"})"));
}

// Le dépôt attend le verrou : la tâche principale, qui le tenait, n'y trouve pas l'écriture que la tâche Bluetooth s'apprête à déposer.
TEST_F(ConfigurationMailboxTest, DepositsOnlyOnceTheLockIsHeld)
{
    std::optional<std::string> takenByTheMainTask;
    lock.beforeLock = [this, &takenByTheMainTask]() { takenByTheMainTask = mailbox.Take(); };

    mailbox.Deposit(R"({"wifiSsid":"Maison"})");

    EXPECT_EQ(takenByTheMainTask, std::nullopt);
    EXPECT_EQ(mailbox.Take(), std::optional<std::string>(R"({"wifiSsid":"Maison"})"));
}

// La prise attend le verrou : l'écriture que la tâche Bluetooth, qui le tenait, vient de déposer est celle qui est prise.
TEST_F(ConfigurationMailboxTest, TakesOnlyOnceTheLockIsHeld)
{
    mailbox.Deposit(R"({"wifiSsid":"Maison"})");
    lock.beforeLock = [this]() { mailbox.Deposit(R"({"wifiSsid":"Bureau"})"); };

    const std::optional<std::string> taken = mailbox.Take();

    EXPECT_EQ(taken, std::optional<std::string>(R"({"wifiSsid":"Bureau"})"));
    EXPECT_EQ(mailbox.Take(), std::nullopt);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
