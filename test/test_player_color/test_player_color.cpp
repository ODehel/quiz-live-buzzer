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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
