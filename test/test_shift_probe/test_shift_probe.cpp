#include <gtest/gtest.h>
#include <array>
#include <string>
// Nommés ici pour PlatformIO : il ne lie une bibliothèque de `lib/` que si un fichier compilé la nomme, pas un en-tête lu par un chemin relatif.
#include "ConfigurationStore.h"
#include "RgbPanelProfile.h"
#include "StationConnection.h"
// Les sondes jetables vivent dans `tools/` : leur logique pure y est lue par un chemin relatif, hors de `lib/`.
#include "../../tools/shift-probe/ShiftPlan.h"
#include "../../tools/bounce-trial/EspRgbSignals.h"

using namespace ShiftProbe;

// Les trois réglages comparés sur l'Advance, nommés et chiffrés sur la ligne `PROBE START` : le contrat lu par le script de smoke (`tools/shift-probe/README.md`).
struct SettingCase
{
    Setting setting;
    const char *startLine;
};

class ShiftProbeSettingTest : public ::testing::TestWithParam<SettingCase>
{
};

TEST_P(ShiftProbeSettingTest, TheStartLineGivesTheSettingAndItsFrequency)
{
    EXPECT_EQ(StartLine(GetParam().setting), GetParam().startLine);
}

INSTANTIATE_TEST_SUITE_P(Settings, ShiftProbeSettingTest,
                         ::testing::Values(SettingCase{Direct16, "PROBE START direct16 16000000"}, SettingCase{Direct12, "PROBE START direct12 12000000"},
                                           SettingCase{Bounce16, "PROBE START bounce16 16000000"}));

// La sonde directe ne redémarre d'elle-même qu'entre `direct16` et `direct12` : toute autre remise à zéro (mise sous tension, RST, DTR/RTS) reprend au premier réglage.
TEST(ShiftProbeBootTest, AnyOtherResetStartsWithTheFirstSetting)
{
    EXPECT_STREQ(DirectSettingAtBoot(false).name, "direct16");
}

TEST(ShiftProbeBootTest, TheRestartOfTheProbeGoesOnWithTheSecondSetting)
{
    EXPECT_STREQ(DirectSettingAtBoot(true).name, "direct12");
}

// Les quatre passages d'un réglage, dans l'ordre joué : l'image fixe puis le chrono et le clignotement, au repos puis sous le flot UDP.
TEST(ShiftProbePassageTest, ThePassagesAreS0AndS5IdleThenS0AndS5UnderTraffic)
{
    std::string order;
    for (const Passage &passage : Passages)
        order += WaitLine(passage.scenario, passage.stage) + "\n";

    EXPECT_EQ(order, "PROBE WAIT S0 idle\nPROBE WAIT S5 idle\nPROBE WAIT S0 traffic\nPROBE WAIT S5 traffic\n");
}

// L'en-tête de l'écran mesuré dit ce qu'on regarde, pour le retrouver sur la vidéo.
TEST(ShiftProbePassageTest, TheHeaderNamesTheScenarioTheSettingAndTheStage)
{
    EXPECT_EQ(Header(Scenario::StillImage, Direct12, Stage::Idle), "S0 · direct12 · Wi-Fi au repos");
    EXPECT_EQ(Header(Scenario::CountdownAndBlink, Bounce16, Stage::Traffic), "S5 · bounce16 · Wi-Fi + trafic");
}

// L'écran de pause annonce le passage suivant en clair.
TEST(ShiftProbePassageTest, ThePauseNamesTheNextScenario)
{
    EXPECT_EQ(Title(Scenario::StillImage), "S0 · image fixe");
    EXPECT_EQ(Title(Scenario::CountdownAndBlink), "S5 · chrono et clignotement");
}

TEST(ShiftProbeLineTest, TheLinesOfAPassageNameItsScenarioAndItsStage)
{
    StepDurations durations;
    durations.Add(300);
    durations.Add(101);

    EXPECT_EQ(BeginLine(Scenario::StillImage, Stage::Traffic), "PROBE BEGIN S0 traffic");
    EXPECT_EQ(StepLine(Scenario::CountdownAndBlink, Stage::Idle, 20, 41234), "PROBE STEP S5 idle i=20 us=41234");
    EXPECT_EQ(EndLine(Scenario::CountdownAndBlink, Stage::Traffic, durations, 9876543), "PROBE END S5 traffic n=2 min=101 max=300 avg=200 rx=9876543");
}

// L'image fixe ne redessine rien : sa ligne de fin ne porte aucune durée, seulement les octets UDP reçus.
TEST(ShiftProbeLineTest, TheEndLineOfTheStillImageGivesOnlyTheReceivedBytes)
{
    EXPECT_EQ(StillImageEndLine(Stage::Idle, 0), "PROBE END S0 idle rx=0");
    EXPECT_EQ(StillImageEndLine(Stage::Traffic, 9800000), "PROBE END S0 traffic rx=9800000");
}

// Le pilote de l'ESP-IDF n'a pas démarré : sans dalle, l'essai du tampon rapide s'arrête là.
TEST(ShiftProbeLineTest, ThePanelErrorLineTellsThatTheDriverDidNotStart)
{
    EXPECT_EQ(PanelErrorLine(), "PROBE ERROR PANEL");
}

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
