#include <gtest/gtest.h>
#include <iterator>
#include <string>
#include <vector>
#include "FontMetrics.h"
#include "PodiumLayout.h"
#include "ProportionalTextMeasurer.h"
#include "../fixtures/OswaldRegular30Advances.h"

// Le podium de US-FW-018 (CA-2 à CA-4) sur les largeurs réelles d'Oswald 30 px, la police des noms et des scores (taille 2 de `GfxScreen`).
// Copie de la fabrique de `test_text_layout` (dette « Largeurs de test copiées de la police »).
static ProportionalTextMeasurer Oswald30()
{
    std::vector<std::pair<uint32_t, int>> extras;
    for (size_t i = 0; i < std::size(OswaldRegular30ExtraCodes); ++i)
        extras.emplace_back(OswaldRegular30ExtraCodes[i], OswaldRegular30ExtraAdvances[i]);
    return ProportionalTextMeasurer({FontMetrics((OswaldRegular30YAdvance * 100 + 50) / 100, std::vector<int>(std::begin(OswaldRegular30Advances), std::end(OswaldRegular30Advances)), extras)});
}

class PodiumLayoutTest : public ::testing::Test
{
protected:
    ProportionalTextMeasurer measurer = Oswald30();
    PodiumLayout layout{measurer, 0};
};

TEST_F(PodiumLayoutTest, ASingleRowIsTheFirstStepAloneInTheCentreColumnWithItsCrown)
{
    const std::vector<PodiumColumn> columns = layout.Compute({{1, "Camille", 195}});

    ASSERT_EQ(columns.size(), 1u);
    EXPECT_EQ(columns[0].x, 274); // 12 + 250 + 12 : la colonne du milieu de la bande de 776 px
    EXPECT_EQ(columns[0].width, 250);
    EXPECT_EQ(columns[0].stepHeight, 128);
    EXPECT_EQ(columns[0].rank, "1");
    EXPECT_EQ(columns[0].name, "Camille");
    EXPECT_EQ(columns[0].score, "195 pts");
    EXPECT_TRUE(columns[0].crowned);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
