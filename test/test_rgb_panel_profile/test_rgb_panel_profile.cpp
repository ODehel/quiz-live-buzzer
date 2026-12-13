#include <gtest/gtest.h>
#include "RgbPanelProfile.h"

// Le brochage actuel du `LGFX` de `src/main.cpp` (CrowPanel Basic 5.0), caractérisé avant son déplacement : B0-B4, G0-G5, R0-R4 dans l'ordre de `pin_d0` à `pin_d15`.
TEST(RgbPanelProfileTest, TheBasicWiringIsTheCurrentOneOfTheBuzzer)
{
    constexpr std::array<int, 16> dataPins{8, 3, 46, 9, 1, 5, 6, 7, 15, 16, 4, 45, 48, 47, 21, 14};

    EXPECT_EQ(RgbPanelProfiles::Basic.dataPins, dataPins);
    EXPECT_EQ(RgbPanelProfiles::Basic.dataEnablePin, 40);
    EXPECT_EQ(RgbPanelProfiles::Basic.vsyncPin, 41);
    EXPECT_EQ(RgbPanelProfiles::Basic.hsyncPin, 39);
    EXPECT_EQ(RgbPanelProfiles::Basic.pixelClockPin, 0);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
