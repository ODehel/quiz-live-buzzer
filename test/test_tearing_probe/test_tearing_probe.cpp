#include <gtest/gtest.h>
#include <array>
#include <optional>
#include <string>
#include "BoardPanel.h"
// La sonde jetable vit dans `tools/tearing-probe/` (décision #244) : sa logique pure y est lue par un chemin relatif, hors de `lib/`.
#include "../../tools/tearing-probe/ProbePlan.h"

using namespace TearingProbe;

// Les fréquences validées par Olivier, dans l'ordre : 15 MHz (celle du Basic aujourd'hui), puis 12 et 10 MHz.
TEST(TearingProbeFrequencyTest, TheFrequenciesAreTheBasicOneThenTwelveThenTenMegahertz)
{
    constexpr std::array<uint32_t, 3> expected{15000000, 12000000, 10000000};

    EXPECT_EQ(PixelFrequenciesHz, expected);
}

// Après un `esp_restart()` de la sonde, la mémoire RTC porte la marque et l'indice de la fréquence suivante : on la reprend.
TEST(TearingProbeBootTest, ASoftwareRestartWithTheMarkerResumesAtTheRetainedFrequency)
{
    EXPECT_EQ(FrequencyIndexAtBoot(true, RetainedMarker, 1), 1u);
}

// Hors de ce cas, la mesure repart de la première fréquence : mise sous tension ou reset (mémoire RTC quelconque), marque absente, indice hors de la liste.
struct BootCase
{
    const char *name;
    bool restartedBySoftware;
    uint32_t retainedMarker;
    uint32_t retainedIndex;
};

class TearingProbeBootStartTest : public ::testing::TestWithParam<BootCase>
{
};

TEST_P(TearingProbeBootStartTest, TheMeasureStartsAtTheFirstFrequency)
{
    const BootCase &boot = GetParam();

    EXPECT_EQ(FrequencyIndexAtBoot(boot.restartedBySoftware, boot.retainedMarker, boot.retainedIndex), 0u);
}

INSTANTIATE_TEST_SUITE_P(
    Boots, TearingProbeBootStartTest,
    ::testing::Values(BootCase{"PowerOnWithTheMarker", false, RetainedMarker, 1},
                      BootCase{"RestartWithoutTheMarker", true, RetainedMarker + 1, 1},
                      BootCase{"RestartPastTheLastFrequency", true, RetainedMarker, static_cast<uint32_t>(PixelFrequenciesHz.size())}),
    [](const ::testing::TestParamInfo<BootCase> &info) { return std::string(info.param.name); });

// La dernière fréquence de la liste se reprend encore : la borne haute, côté dedans.
TEST(TearingProbeBootTest, ASoftwareRestartResumesAtTheLastFrequency)
{
    const auto last = static_cast<uint32_t>(PixelFrequenciesHz.size() - 1);

    EXPECT_EQ(FrequencyIndexAtBoot(true, RetainedMarker, last), last);
}

// Après les trois scénarios d'une fréquence, la sonde passe à la suivante (redémarrage), puis s'arrête après la dernière.
TEST(TearingProbeFrequencyTest, TheNextFrequencyFollowsInTheList)
{
    EXPECT_EQ(NextFrequencyIndex(0), std::optional<size_t>{1});
    EXPECT_EQ(NextFrequencyIndex(1), std::optional<size_t>{2});
}

TEST(TearingProbeFrequencyTest, NoFrequencyFollowsTheLastOne)
{
    EXPECT_EQ(NextFrequencyIndex(PixelFrequenciesHz.size() - 1), std::nullopt);
}

// Les trois scénarios, dans l'ordre joué à chaque fréquence : le vrai clignotement, l'écriture en PSRAM hors image, l'envoi plein écran.
TEST(TearingProbeScenarioTest, TheScenariosAreLabelledS1ToS3InTheirPlayingOrder)
{
    ASSERT_EQ(Scenarios.size(), 3u);
    EXPECT_STREQ(Label(Scenarios[0]), "S1");
    EXPECT_STREQ(Label(Scenarios[1]), "S2");
    EXPECT_STREQ(Label(Scenarios[2]), "S3");
    EXPECT_EQ(Scenarios[0], Scenario::ZoneBlink);
    EXPECT_EQ(Scenarios[1], Scenario::PsramWrite);
    EXPECT_EQ(Scenarios[2], Scenario::FullScreenPush);
}

// Les durées des actions d'un scénario, résumées à sa fin : nombre, plus courte, plus longue, moyenne entière (arrondie vers le bas), en µs.
TEST(TearingProbeDurationsTest, TheDurationsAreSummedUpByCountMinimumMaximumAndAverage)
{
    StepDurations durations;

    durations.Add(300);
    durations.Add(100);
    durations.Add(201);

    EXPECT_EQ(durations.Count(), 3u);
    EXPECT_EQ(durations.Minimum(), 100u);
    EXPECT_EQ(durations.Maximum(), 300u);
    EXPECT_EQ(durations.Average(), 200u);
}

// Sans action mesurée (scénario interrompu), tout vaut 0 : pas de division par zéro.
TEST(TearingProbeDurationsTest, NoDurationSumsUpToZeroes)
{
    const StepDurations durations;

    EXPECT_EQ(durations.Count(), 0u);
    EXPECT_EQ(durations.Minimum(), 0u);
    EXPECT_EQ(durations.Maximum(), 0u);
    EXPECT_EQ(durations.Average(), 0u);
}

// Les lignes du port série, le contrat lu par le script de smoke (`tools/tearing-probe/README.md`) : préfixe `PROBE `, champs séparés par une espace.
TEST(TearingProbeLineTest, TheStartLineGivesTheFrequency)
{
    EXPECT_EQ(StartLine(15000000), "PROBE START 15000000");
}

// Chaque ligne d'un scénario nomme son palier de Wi-Fi (`off`, `idle`, `traffic`) à la place de la fréquence, la même pour toute la mesure.
struct StageCase
{
    Stage stage;
    const char *label;
};

class TearingProbeStageLineTest : public ::testing::TestWithParam<StageCase>
{
};

TEST_P(TearingProbeStageLineTest, TheWaitLineGivesTheNextScenarioAndItsStage)
{
    const StageCase &stage = GetParam();

    EXPECT_EQ(WaitLine(Scenario::ZoneBlink, stage.stage), std::string("PROBE WAIT S1 ") + stage.label);
}

INSTANTIATE_TEST_SUITE_P(Stages, TearingProbeStageLineTest,
                         ::testing::Values(StageCase{Stage::Off, "off"}, StageCase{Stage::Idle, "idle"}, StageCase{Stage::Traffic, "traffic"}),
                         [](const ::testing::TestParamInfo<StageCase> &info) { return std::string(info.param.label); });

TEST(TearingProbeLineTest, TheBeginLineGivesTheScenarioAndItsStage)
{
    EXPECT_EQ(BeginLine(Scenario::ZoneBlink, Stage::Idle), "PROBE BEGIN S1 idle");
}

TEST(TearingProbeLineTest, TheStepLineGivesTheStepNumberAndItsDuration)
{
    EXPECT_EQ(StepLine(Scenario::FullScreenPush, Stage::Traffic, 7, 41234), "PROBE STEP S3 traffic i=7 us=41234");
}

// La fin d'un scénario résume les durées, puis les octets UDP reçus pendant ses 10 s.
TEST(TearingProbeLineTest, TheEndLineSumsUpTheDurationsAndTheReceivedBytes)
{
    StepDurations durations;
    durations.Add(300);
    durations.Add(100);

    EXPECT_EQ(EndLine(Scenario::ZoneBlink, Stage::Traffic, durations, 9876543), "PROBE END S1 traffic n=2 min=100 max=300 avg=200 rx=9876543");
}

TEST(TearingProbeLineTest, TheErrorLineGivesTheScenarioTheStageAndTheReason)
{
    EXPECT_EQ(ErrorLine(Scenario::FullScreenPush, Stage::Traffic, "no-psram"), "PROBE ERROR S3 traffic no-psram");
}

TEST(TearingProbeLineTest, TheDoneLineEndsTheMeasure)
{
    EXPECT_EQ(DoneLine(), "PROBE DONE");
}

// Un scénario dure 10 s, une action toutes les 500 ms (la demi-période du clignotement de `RetainingScreen`) : 20 actions.
TEST(TearingProbeScheduleTest, AScenarioPlaysTwentyStepsOfFiveHundredMilliseconds)
{
    EXPECT_EQ(StepMilliseconds, 500u);
    EXPECT_EQ(StepsPerScenario, 20u);
}

// S1 part de l'écran affiché (phase allumée) : la 1re action éteint la zone, la 2e la rallume, et ainsi de suite ; la 20e finit allumée.
TEST(TearingProbeScheduleTest, TheBlinkStepsAlternateFromOffToLit)
{
    EXPECT_EQ(BlinkPhaseOfStep(1), BlinkPhase::Off);
    EXPECT_EQ(BlinkPhaseOfStep(2), BlinkPhase::Lit);
    EXPECT_EQ(BlinkPhaseOfStep(StepsPerScenario), BlinkPhase::Lit);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
