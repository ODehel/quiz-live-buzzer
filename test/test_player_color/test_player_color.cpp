#include <gtest/gtest.h>
#include <optional>
#include <string>
#include "Palette.h"
#include "PlayerColor.h"

// La couleur du joueur vient du compte du buzzer, l'`username` de l'`auth_success` (US-FW-009 CA-9, charte § 3) : `quiz_buzzer_NN` donne la couleur N.
TEST(PlayerColorTest, TheSecondAccountHasTheSecondColor)
{
    EXPECT_EQ(PlayerColor::ForAccount("quiz_buzzer_02"), std::optional<uint32_t>{0x5B8DEFu});
}

// Les dix comptes que le hub crée (`quiz_buzzer_01` à `quiz_buzzer_10`) : le compte N a la couleur N de la palette, la N-ième de la charte.
struct AccountColorCase
{
    std::string account;
    uint32_t color;
};

class AccountColorTest : public ::testing::TestWithParam<AccountColorCase>
{
};

TEST_P(AccountColorTest, EachOfTheTenAccountsHasItsOwnColor)
{
    EXPECT_EQ(PlayerColor::ForAccount(GetParam().account), std::optional<uint32_t>{GetParam().color});
}

INSTANTIATE_TEST_SUITE_P(
    TheTenAccountsOfTheHub,
    AccountColorTest,
    ::testing::Values(AccountColorCase{"quiz_buzzer_01", 0x4DD4E8u}, AccountColorCase{"quiz_buzzer_02", 0x5B8DEFu}, AccountColorCase{"quiz_buzzer_03", 0x9D6BFFu},
                      AccountColorCase{"quiz_buzzer_04", 0xFF4D8Fu}, AccountColorCase{"quiz_buzzer_05", 0xFF7A59u}, AccountColorCase{"quiz_buzzer_06", 0xFBBF24u},
                      AccountColorCase{"quiz_buzzer_07", 0xA3E635u}, AccountColorCase{"quiz_buzzer_08", 0x4ADE80u}, AccountColorCase{"quiz_buzzer_09", 0x34D399u},
                      AccountColorCase{"quiz_buzzer_10", 0x7C5CF5u}),
    [](const ::testing::TestParamInfo<AccountColorCase> &info) { return info.param.account; });

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
