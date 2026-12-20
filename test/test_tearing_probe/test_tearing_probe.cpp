#include <gtest/gtest.h>
#include "BoardPanel.h"
// La sonde jetable vit dans `tools/tearing-probe/` (décision #244) : sa logique pure y est lue par un chemin relatif, hors de `lib/`.
#include "../../tools/tearing-probe/ProbePlan.h"

using namespace TearingProbe;

// Après un `esp_restart()` de la sonde, la mémoire RTC porte la marque et l'indice de la fréquence suivante : on la reprend.
TEST(TearingProbeBootTest, ASoftwareRestartWithTheMarkerResumesAtTheRetainedFrequency)
{
    EXPECT_EQ(FrequencyIndexAtBoot(true, RetainedMarker, 1), 1u);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
