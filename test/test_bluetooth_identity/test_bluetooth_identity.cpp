#include <gtest/gtest.h>

#include <optional>
#include <ostream>
#include <string>
#include "../mocks/ConfigurationFakes.h"
#include "BluetoothIdentity.h"

TEST(BluetoothIdentityTest, WithoutASavedConfigurationTheAccountIsNull)
{
    EXPECT_EQ(BluetoothIdentity(std::nullopt), R"({"account":null})");
}

TEST(BluetoothIdentityTest, WithAValidSavedAccountGivesItsName)
{
    EXPECT_EQ(BluetoothIdentity(ValidConfiguration()), R"({"account":"quiz_buzzer_01"})");
}

TEST(BluetoothIdentityTest, EscapesTheNameInJson)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.accountName = "quiz\"buzzer\\01";

    EXPECT_EQ(BluetoothIdentity(configuration), R"({"account":"quiz\"buzzer\\01"})");
}

// US-FW-025 CA-9 : le compte d'un buzzer sans empreinte reste rendu, Angular n'a pas à le recréer ; l'empreinte n'est jamais exposée (CA-5).
TEST(BluetoothIdentityTest, WithoutAHubFingerprintGivesTheSavedAccountAlone)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.hubFingerprint = "";

    EXPECT_EQ(BluetoothIdentity(configuration), R"({"account":"quiz_buzzer_01"})");
}

struct SavedAccount
{
    const char *name;
    std::string accountName;
    std::string accountPassword;
};

std::ostream &operator<<(std::ostream &out, const SavedAccount &account)
{
    return out << account.name;
}

BuzzerConfiguration WithAccount(const SavedAccount &account)
{
    BuzzerConfiguration configuration = ValidConfiguration();
    configuration.accountName = account.accountName;
    configuration.accountPassword = account.accountPassword;
    return configuration;
}

// Un compte hors des bornes de US-FW-022 CA-7, ou absent (nom vide), n'est pas un compte enregistré : Angular devra en envoyer un (US-FW-024 CA-5).
class AccountOutOfItsBoundsTest : public ::testing::TestWithParam<SavedAccount>
{
};

TEST_P(AccountOutOfItsBoundsTest, GivesANullAccount)
{
    EXPECT_EQ(BluetoothIdentity(WithAccount(GetParam())), R"({"account":null})");
}

INSTANTIATE_TEST_SUITE_P(BluetoothIdentityTest, AccountOutOfItsBoundsTest,
                         ::testing::Values(SavedAccount{"EmptyName", "", "account-secret"},
                                           SavedAccount{"NameOf65Bytes", std::string(65, 'n'), "account-secret"},
                                           SavedAccount{"PasswordOf11Bytes", "quiz_buzzer_01", std::string(11, 'p')},
                                           SavedAccount{"PasswordOf73Bytes", "quiz_buzzer_01", std::string(73, 'p')}),
                         [](const ::testing::TestParamInfo<SavedAccount> &info)
                         { return std::string(info.param.name); });

class AccountWithinItsBoundsTest : public ::testing::TestWithParam<SavedAccount>
{
};

TEST_P(AccountWithinItsBoundsTest, GivesItsName)
{
    EXPECT_EQ(BluetoothIdentity(WithAccount(GetParam())), R"({"account":")" + GetParam().accountName + R"("})");
}

INSTANTIATE_TEST_SUITE_P(BluetoothIdentityTest, AccountWithinItsBoundsTest,
                         ::testing::Values(SavedAccount{"NameOf1Byte", "n", "account-secret"},
                                           SavedAccount{"NameOf64Bytes", std::string(64, 'n'), "account-secret"},
                                           SavedAccount{"PasswordOf12Bytes", "quiz_buzzer_01", std::string(12, 'p')},
                                           SavedAccount{"PasswordOf72Bytes", "quiz_buzzer_01", std::string(72, 'p')}),
                         [](const ::testing::TestParamInfo<SavedAccount> &info)
                         { return std::string(info.param.name); });

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
