#include <gtest/gtest.h>
#include <algorithm>
#include <set>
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

// Les timings du `LGFX` actuel : 15 MHz, polarités 0, impulsions de 4, porches 8/43 (horizontal) et 8/12 (vertical) ; `pclk_active_neg` 1, `de_idle_high` et `pclk_idle_high` 0.
TEST(RgbPanelProfileTest, TheBasicTimingsAreTheCurrentOnesOfTheBuzzer)
{
    const RgbPanelProfile &basic = RgbPanelProfiles::Basic;

    EXPECT_EQ(basic.writeFrequencyHz, 15000000u);
    EXPECT_FALSE(basic.hsyncPolarity);
    EXPECT_EQ(basic.hsyncFrontPorch, 8);
    EXPECT_EQ(basic.hsyncPulseWidth, 4);
    EXPECT_EQ(basic.hsyncBackPorch, 43);
    EXPECT_FALSE(basic.vsyncPolarity);
    EXPECT_EQ(basic.vsyncFrontPorch, 8);
    EXPECT_EQ(basic.vsyncPulseWidth, 4);
    EXPECT_EQ(basic.vsyncBackPorch, 12);
    EXPECT_TRUE(basic.pixelClockActiveNegative);
    EXPECT_FALSE(basic.dataEnableIdleHigh);
    EXPECT_FALSE(basic.pixelClockIdleHigh);
}

// CrowPanel Advance 5.0, source officielle : github.com/Elecrow-RD/CrowPanel-Advance-5-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480 (commit a4aed2f),
// `example/V1.2_and_V1.3/PlatformIO/include/LovyanGFX_Driver.h` : B0-B4, G0-G5, R0-R4, puis DE 42, VSYNC 41, HSYNC 40, PCLK 39.
TEST(RgbPanelProfileTest, TheAdvanceWiringIsTheOneOfTheElecrowExample)
{
    constexpr std::array<int, 16> dataPins{21, 47, 48, 45, 38, 9, 10, 11, 12, 13, 14, 7, 17, 18, 3, 46};

    EXPECT_EQ(RgbPanelProfiles::Advance.dataPins, dataPins);
    EXPECT_EQ(RgbPanelProfiles::Advance.dataEnablePin, 42);
    EXPECT_EQ(RgbPanelProfiles::Advance.vsyncPin, 41);
    EXPECT_EQ(RgbPanelProfiles::Advance.hsyncPin, 40);
    EXPECT_EQ(RgbPanelProfiles::Advance.pixelClockPin, 39);
}

// Même fichier : `freq_write` 18 MHz, polarités 1, `hsync_pulse_width` 4, porches 8, `pclk_idle_high` 1.
TEST(RgbPanelProfileTest, TheAdvanceTimingsAreThoseOfTheElecrowExample)
{
    const RgbPanelProfile &advance = RgbPanelProfiles::Advance;

    EXPECT_EQ(advance.writeFrequencyHz, 18000000u);
    EXPECT_TRUE(advance.hsyncPolarity);
    EXPECT_EQ(advance.hsyncFrontPorch, 8);
    EXPECT_EQ(advance.hsyncPulseWidth, 4);
    EXPECT_EQ(advance.hsyncBackPorch, 8);
    EXPECT_TRUE(advance.vsyncPolarity);
    EXPECT_EQ(advance.vsyncFrontPorch, 8);
    EXPECT_EQ(advance.vsyncPulseWidth, 4);
    EXPECT_EQ(advance.vsyncBackPorch, 8);
    EXPECT_TRUE(advance.pixelClockActiveNegative);
    EXPECT_FALSE(advance.dataEnableIdleHigh);
    EXPECT_TRUE(advance.pixelClockIdleHigh);
}

// Les deux dalles de la gamme sont en 800 x 480 : la taille suit le profil, `main.cpp` n'a plus à la porter.
TEST(RgbPanelProfileTest, BothPanelsAreEightHundredByFourHundredEighty)
{
    EXPECT_EQ(RgbPanelProfiles::Basic.width, 800);
    EXPECT_EQ(RgbPanelProfiles::Basic.height, 480);
    EXPECT_EQ(RgbPanelProfiles::Advance.width, 800);
    EXPECT_EQ(RgbPanelProfiles::Advance.height, 480);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
