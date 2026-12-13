#include <gtest/gtest.h>
#include "TouchPanelProfile.h"

// Le câblage actuel du tactile du buzzer (CrowPanel Basic 5.0, `Gt911TouchReader`) : GT911 sur le bus 19/20 (`Wire.begin(19, 20)`),
// adresse par défaut de TAMC_GT911 (0x5D), remis à zéro par l'expandeur PCA9557 (`ResetTouchSequence`).
TEST(TouchPanelProfileTest, TheBasicWiringIsTheCurrentOneOfTheBuzzer)
{
    const TouchPanelProfile &basic = TouchPanelProfiles::Basic;

    EXPECT_EQ(basic.sdaPin, 19);
    EXPECT_EQ(basic.sclPin, 20);
    EXPECT_EQ(basic.i2cAddress, 0x5D);
    EXPECT_TRUE(basic.resetThroughExpander);
}

// CrowPanel Advance 5.0, source officielle : github.com/Elecrow-RD/CrowPanel-Advance-5-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480 (commit a4aed2f),
// `example/V1.2_and_V1.3/Arduino/lesson-03/BigInch_LVGL/LovyanGFX_Driver.h` : GT911 à 0x5D sur SDA 15, SCL 16 (le bus du contrôleur 0x30), `pin_rst = -1` :
// aucun expandeur PCA9557 sur cette carte.
TEST(TouchPanelProfileTest, TheAdvanceTouchSitsOnTheBoardControllerBusWithoutExpander)
{
    const TouchPanelProfile &advance = TouchPanelProfiles::Advance;

    EXPECT_EQ(advance.sdaPin, 15);
    EXPECT_EQ(advance.sclPin, 16);
    EXPECT_EQ(advance.i2cAddress, 0x5D);
    EXPECT_FALSE(advance.resetThroughExpander);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
