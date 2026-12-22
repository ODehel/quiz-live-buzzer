#include <gtest/gtest.h>
#include <string>
#include "BoardPanel.h"
#include "ConfigurationStore.h"
#include "Countdown.h"
#include "StationConnection.h"
#include "../mocks/ConfigurationFakes.h"
#include "../mocks/StationFakes.h"
// La sonde jetable vit dans `tools/tearing-probe/` (décision #244) : sa logique pure y est lue par un chemin relatif, hors de `lib/`.
#include "../../tools/tearing-probe/ProbePlan.h"

using namespace TearingProbe;

// Une seule fréquence de pixel, celle du Basic (15 MHz) : la sonde ne redémarre plus entre deux fréquences.
TEST(TearingProbeFrequencyTest, TheFrequencyIsTheOneOfTheBasic)
{
    EXPECT_EQ(PixelFrequencyHz, 15000000u);
}

// Les trois scénarios, dans l'ordre joué à chaque palier : le vrai clignotement (S1), le chrono seul (S4), le chrono et le clignotement ensemble (S5). S2 et S3 sont retirés.
TEST(TearingProbeScenarioTest, TheScenariosAreS1ThenS4ThenS5)
{
    ASSERT_EQ(Scenarios.size(), 3u);
    EXPECT_EQ(Scenarios[0], Scenario::ZoneBlink);
    EXPECT_EQ(Scenarios[1], Scenario::CountdownTick);
    EXPECT_EQ(Scenarios[2], Scenario::CountdownAndBlink);
    EXPECT_STREQ(Label(Scenarios[0]), "S1");
    EXPECT_STREQ(Label(Scenarios[1]), "S4");
    EXPECT_STREQ(Label(Scenarios[2]), "S5");
}

// Les trois paliers, dans l'ordre joué : Wi-Fi coupé, Wi-Fi connecté au repos, Wi-Fi sous un flot UDP.
TEST(TearingProbeStageTest, TheStagesAreOffThenIdleThenTraffic)
{
    ASSERT_EQ(Stages.size(), 3u);
    EXPECT_EQ(Stages[0], Stage::Off);
    EXPECT_EQ(Stages[1], Stage::Idle);
    EXPECT_EQ(Stages[2], Stage::Traffic);
}

// La sonde rejoint le Wi-Fi avant le premier palier qui s'en sert : tous sauf `off`.
TEST(TearingProbeStageTest, OnlyTheOffStageIsPlayedWithoutTheWifi)
{
    EXPECT_FALSE(UsesWifi(Stage::Off));
    EXPECT_TRUE(UsesWifi(Stage::Idle));
    EXPECT_TRUE(UsesWifi(Stage::Traffic));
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
    const char *title;
};

class TearingProbeStageLineTest : public ::testing::TestWithParam<StageCase>
{
};

TEST_P(TearingProbeStageLineTest, TheWaitLineGivesTheNextScenarioAndItsStage)
{
    const StageCase &stage = GetParam();

    EXPECT_EQ(WaitLine(Scenario::ZoneBlink, stage.stage), std::string("PROBE WAIT S1 ") + stage.label);
}

// L'écran nomme le palier en clair (« Prochain : S1 · vrai clignotement · Wi-Fi + trafic »), pour le retrouver sur la vidéo.
TEST_P(TearingProbeStageLineTest, TheStageHasATitleOnTheScreen)
{
    const StageCase &stage = GetParam();

    EXPECT_EQ(std::string(StageTitle(stage.stage)), stage.title);
}

INSTANTIATE_TEST_SUITE_P(Stages, TearingProbeStageLineTest,
                         ::testing::Values(StageCase{Stage::Off, "off", "Wi-Fi coupé"}, StageCase{Stage::Idle, "idle", "Wi-Fi connecté au repos"},
                                           StageCase{Stage::Traffic, "traffic", "Wi-Fi + trafic"}),
                         [](const ::testing::TestParamInfo<StageCase> &info) { return std::string(info.param.label); });

TEST(TearingProbeLineTest, TheBeginLineGivesTheScenarioAndItsStage)
{
    EXPECT_EQ(BeginLine(Scenario::ZoneBlink, Stage::Idle), "PROBE BEGIN S1 idle");
}

TEST(TearingProbeLineTest, TheStepLineGivesTheStepNumberAndItsDuration)
{
    EXPECT_EQ(StepLine(Scenario::CountdownTick, Stage::Traffic, 7, 41234), "PROBE STEP S4 traffic i=7 us=41234");
}

// La fin d'un scénario résume les durées, puis les octets UDP reçus pendant ses 10 s.
TEST(TearingProbeLineTest, TheEndLineSumsUpTheDurationsAndTheReceivedBytes)
{
    StepDurations durations;
    durations.Add(300);
    durations.Add(100);

    EXPECT_EQ(EndLine(Scenario::ZoneBlink, Stage::Traffic, durations, 9876543), "PROBE END S1 traffic n=2 min=100 max=300 avg=200 rx=9876543");
}

// Le Wi-Fi rejoint : l'adresse IPv4 de la sonde, pointée (celle où le script envoie le flot UDP), et la puissance reçue en dBm.
TEST(TearingProbeLineTest, TheWifiLineGivesTheAddressAndTheSignalStrength)
{
    EXPECT_EQ(WifiLine({192, 168, 0, 255}, -61), "PROBE WIFI 192.168.0.255 rssi=-61");
}

// Le Wi-Fi non rejoint : aucune configuration enregistrée lisible, ou pas connecté en 30 s. La mesure s'arrête là.
struct WifiFailureCase
{
    WifiFailure failure;
    const char *line;
};

class TearingProbeWifiFailureLineTest : public ::testing::TestWithParam<WifiFailureCase>
{
};

TEST_P(TearingProbeWifiFailureLineTest, TheWifiErrorLineGivesTheReason)
{
    const WifiFailureCase &failure = GetParam();

    EXPECT_EQ(WifiErrorLine(failure.failure), failure.line);
}

INSTANTIATE_TEST_SUITE_P(Failures, TearingProbeWifiFailureLineTest,
                         ::testing::Values(WifiFailureCase{WifiFailure::NoConfiguration, "PROBE ERROR WIFI no-config"},
                                           WifiFailureCase{WifiFailure::NoConnection, "PROBE ERROR WIFI no-connection"}));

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

// S4 et S5 : le chrono affiche 20 s, puis chaque action le fait passer à la seconde suivante ; la 20e action finit à 0 s. Chaque valeur est différente de la précédente : chaque action redessine.
TEST(TearingProbeScheduleTest, TheCountdownStepsGoFromTwentySecondsDownToZero)
{
    EXPECT_EQ(CountdownOfStep(0), (Countdown{20, 20}));
    EXPECT_EQ(CountdownOfStep(1), (Countdown{19, 20}));
    EXPECT_EQ(CountdownOfStep(StepsPerScenario), (Countdown{0, 20}));
}

// Le port où la sonde reçoit le flot UDP du script, une fois le Wi-Fi rejoint (`tools/tearing-probe/README.md`).
TEST(TearingProbeTrafficTest, TheProbeListensOnUdpPort47474)
{
    EXPECT_EQ(UdpPort, 47474u);
}

// Le Wi-Fi de la sonde : celui de la configuration enregistrée par le firmware normal, rejoint comme lui (même `StationConnection`, 30 s au plus).
class TearingProbeWifiTest : public ::testing::Test
{
protected:
    FakeConfigurationStorage storage;
    ConfigurationStore store{storage};
    FakeClock clock;
    ClockAdvancingSleeper sleeper{clock};
};

TEST_F(TearingProbeWifiTest, JoinsTheSavedWifi)
{
    store.Save(ValidConfiguration());
    FakeWifiStation wifi{clock, 29900};
    StationConnection connection{wifi, clock, sleeper};

    EXPECT_EQ(JoinSavedWifi(store, connection), std::nullopt);
    EXPECT_EQ(wifi.begunSsid, "Maison");
    EXPECT_EQ(wifi.begunPassword, "wifi-secret");
}

// La configuration est relue, jamais écrite : le bloc enregistré reste tel quel.
TEST_F(TearingProbeWifiTest, NeverWritesTheSavedConfiguration)
{
    store.Save(ValidConfiguration());
    const std::optional<std::string> saved = storage.block;
    FakeWifiStation wifi{clock, 0};
    StationConnection connection{wifi, clock, sleeper};

    JoinSavedWifi(store, connection);

    EXPECT_EQ(storage.writeCount, 1);
    EXPECT_EQ(storage.block, saved);
}

TEST_F(TearingProbeWifiTest, FailsWithoutASavedConfiguration)
{
    FakeWifiStation wifi{clock, 0};
    StationConnection connection{wifi, clock, sleeper};

    EXPECT_EQ(JoinSavedWifi(store, connection), WifiFailure::NoConfiguration);
    EXPECT_EQ(wifi.begunSsid, std::nullopt);
}

TEST_F(TearingProbeWifiTest, FailsWithAnUnreadableSavedConfiguration)
{
    storage.block = "{not json";
    FakeWifiStation wifi{clock, 0};
    StationConnection connection{wifi, clock, sleeper};

    EXPECT_EQ(JoinSavedWifi(store, connection), WifiFailure::NoConfiguration);
    EXPECT_EQ(wifi.begunSsid, std::nullopt);
}

// Comme le firmware normal (`ConfigurationStore::Load`, six champs validés) : une configuration invalide n'est pas jouée, son Wi-Fi n'est pas essayé.
TEST_F(TearingProbeWifiTest, FailsWithAnInvalidSavedConfiguration)
{
    BuzzerConfiguration invalid = ValidConfiguration();
    invalid.hubPort = 0;
    store.Save(invalid);
    FakeWifiStation wifi{clock, 0};
    StationConnection connection{wifi, clock, sleeper};

    EXPECT_EQ(JoinSavedWifi(store, connection), WifiFailure::NoConfiguration);
    EXPECT_EQ(wifi.begunSsid, std::nullopt);
}

TEST_F(TearingProbeWifiTest, FailsWhenTheWifiIsNotJoinedWithinThirtySeconds)
{
    store.Save(ValidConfiguration());
    FakeWifiStation wifi{clock, 60000};
    StationConnection connection{wifi, clock, sleeper};

    EXPECT_EQ(JoinSavedWifi(store, connection), WifiFailure::NoConnection);
    EXPECT_EQ(clock.NowMilliseconds(), 30000u);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
