#include <gtest/gtest.h>
#include <iterator>
#include <string>
#include <vector>
#include "CountdownLayout.h"
#include "FontMetrics.h"
#include "ProportionalTextMeasurer.h"
#include "../fixtures/OswaldRegular38Advances.h"

// La place du chrono (US-FW-011 CA-7, CA-15 ; choix d'Olivier du 2026-12-21, planche C) sur les largeurs réelles d'Oswald 38 px.
// Copie de la fabrique de `test_podium_layout` (dette « Largeurs de test copiées de la police »).
static ProportionalTextMeasurer Oswald38()
{
    std::vector<std::pair<uint32_t, int>> extras;
    for (size_t i = 0; i < std::size(OswaldRegular38ExtraCodes); ++i)
        extras.emplace_back(OswaldRegular38ExtraCodes[i], OswaldRegular38ExtraAdvances[i]);
    return ProportionalTextMeasurer({FontMetrics((OswaldRegular38YAdvance * 100 + 50) / 100, std::vector<int>(std::begin(OswaldRegular38Advances), std::end(OswaldRegular38Advances)), extras)});
}

class CountdownLayoutTest : public ::testing::Test
{
protected:
    ProportionalTextMeasurer measurer = Oswald38();
    CountdownLayout layout{measurer, 0};
    const int reservedWidth = measurer.Width("60 s", 0);
};

TEST_F(CountdownLayoutTest, TheTextIsTheSecondsAlignedOnTheRightMargin)
{
    const CountdownBox box = layout.Compute(Countdown{23, 30});

    EXPECT_EQ(box.text, "23 s");
    EXPECT_EQ(box.textRight, 790);
}

// L'anneau de 44 px est centré dans l'en-tête (y 60 à 120), à 12 px de la place réservée à « 60 s ».
TEST_F(CountdownLayoutTest, TheRingIsCentredInTheHeaderBeforeTheRoomOfSixtySeconds)
{
    const CountdownBox box = layout.Compute(Countdown{23, 30});

    EXPECT_EQ(box.ringCenterY, 90);
    EXPECT_EQ(box.ringCenterX, 790 - reservedWidth - 12 - 22);
}

// Le texte passe de deux chiffres à un seul : l'anneau ne bouge pas.
TEST_F(CountdownLayoutTest, TheRingAndTheRegionStayInPlaceWhateverTheSeconds)
{
    const CountdownBox longest = layout.Compute(Countdown{60, 60});
    for (int seconds = 0; seconds < 60; ++seconds)
    {
        const CountdownBox box = layout.Compute(Countdown{seconds, 60});
        EXPECT_EQ(box.ringCenterX, longest.ringCenterX) << seconds;
        EXPECT_EQ(box.region.x, longest.region.x) << seconds;
        EXPECT_EQ(box.region.width, longest.region.width) << seconds;
    }
}

// La région (CA-15) va du bord gauche de l'anneau à la marge de droite, sur la hauteur de l'anneau (ses pixels extrêmes compris) : elle reste dans l'en-tête, au-dessus des cartes.
TEST_F(CountdownLayoutTest, TheRegionHoldsTheRingAndTheRoomOfTheText)
{
    const CountdownBox box = layout.Compute(Countdown{60, 60});

    EXPECT_EQ(box.region.x, box.ringCenterX - 22);
    EXPECT_EQ(box.region.x + box.region.width, 790);
    EXPECT_EQ(box.region.y, 68);
    EXPECT_EQ(box.region.y + box.region.height, 113);
}

// Le hub borne le temps de 5 à 60 s : aucune de ces valeurs n'est assez large pour toucher l'anneau.
TEST_F(CountdownLayoutTest, NoTextOfTheHubReachesTheRing)
{
    for (int seconds = 0; seconds <= 60; ++seconds)
    {
        const CountdownBox box = layout.Compute(Countdown{seconds, 60});
        EXPECT_GT(box.textRight - measurer.Width(box.text, 0), box.ringCenterX + 22) << box.text;
    }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
