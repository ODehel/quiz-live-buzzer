#include <gtest/gtest.h>
#include <string>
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

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
