#include <gtest/gtest.h>
#include <array>
#include "EspRgbSignals.h"
#include "RgbPanelProfile.h"

// Le pilote de l'ESP-IDF doit rendre la même image que LovyanGFX : les mêmes pixels en mémoire, aux octets échangés (`rgb565_2Byte`, l'octet fort d'abord).
// La ligne de données `n` porte donc le bit `n` du mot relu, et B0 (`dataPins[0]`) est sur la ligne 8, comme dans la table `rgb565sig_tbl` de LovyanGFX 1.3.0.
TEST(EspRgbSignalsTest, TheDataPinsFollowTheSwappedBytesOfLovyanGfx)
{
    const std::array<int, 16> &pins = RgbPanelProfiles::Advance.dataPins;

    const EspRgbSignals signals = EspRgbSignalsOf(RgbPanelProfiles::Advance);

    EXPECT_EQ(signals.dataPins, (std::array<int, 16>{pins[8], pins[9], pins[10], pins[11], pins[12], pins[13], pins[14], pins[15],
                                                     pins[0], pins[1], pins[2], pins[3], pins[4], pins[5], pins[6], pins[7]}));
}

// Les registres de l'horloge de pixel : LovyanGFX 1.3.0 écrit `lcd_ck_out_edge = pclk_idle_high` et `lcd_ck_idle_edge = 0`, sans lire `pclk_active_neg` ; le pilote de l'ESP-IDF
// écrit `lcd_ck_out_edge = pclk_active_neg` et `lcd_ck_idle_edge = pclk_idle_high`.
TEST(EspRgbSignalsTest, ThePixelClockEdgeIsTheOneLovyanGfxDrives)
{
    RgbPanelProfile profile = RgbPanelProfiles::Advance;

    profile.pixelClockIdleHigh = true;
    profile.pixelClockActiveNegative = false;
    EXPECT_TRUE(EspRgbSignalsOf(profile).pixelClockActiveNegative);
    EXPECT_FALSE(EspRgbSignalsOf(profile).pixelClockIdleHigh);

    profile.pixelClockIdleHigh = false;
    profile.pixelClockActiveNegative = true;
    EXPECT_FALSE(EspRgbSignalsOf(profile).pixelClockActiveNegative);
    EXPECT_FALSE(EspRgbSignalsOf(profile).pixelClockIdleHigh);
}

// Les niveaux de repos : la polarité de LovyanGFX est le niveau lui-même (`lcd_hsync_idle_pol`), l'ESP-IDF demande l'inverse pour HSYNC et VSYNC (`idle_low`), le même pour DE.
TEST(EspRgbSignalsTest, TheIdleLevelsAreTheOnesOfLovyanGfx)
{
    RgbPanelProfile profile = RgbPanelProfiles::Advance;
    profile.hsyncPolarity = false;
    profile.vsyncPolarity = true;
    profile.dataEnableIdleHigh = true;

    EXPECT_TRUE(EspRgbSignalsOf(profile).hsyncIdleLow);
    EXPECT_FALSE(EspRgbSignalsOf(profile).vsyncIdleLow);
    EXPECT_TRUE(EspRgbSignalsOf(profile).dataEnableIdleHigh);

    profile.hsyncPolarity = true;
    profile.vsyncPolarity = false;
    profile.dataEnableIdleHigh = false;

    EXPECT_FALSE(EspRgbSignalsOf(profile).hsyncIdleLow);
    EXPECT_TRUE(EspRgbSignalsOf(profile).vsyncIdleLow);
    EXPECT_FALSE(EspRgbSignalsOf(profile).dataEnableIdleHigh);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
