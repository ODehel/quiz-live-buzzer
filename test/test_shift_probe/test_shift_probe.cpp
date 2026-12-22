#include <gtest/gtest.h>
#include <string>
// Nommés ici pour PlatformIO : il ne lie une bibliothèque de `lib/` que si un fichier compilé la nomme, pas un en-tête lu par un chemin relatif.
#include "ConfigurationStore.h"
#include "StationConnection.h"
// Les sondes jetables vivent dans `tools/` : leur logique pure y est lue par un chemin relatif, hors de `lib/`.
#include "../../tools/shift-probe/ShiftPlan.h"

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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
