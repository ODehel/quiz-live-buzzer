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

// Disposition (CA-3) : la première ligne reçue au centre, la deuxième à gauche, la troisième à droite, de la plus haute marche à la plus basse
// (128, 88 et 60 px). Les colonnes se rendent de gauche à droite. Le rang écrit est celui du hub : ici une égalité (1, 1, 3).
TEST_F(PodiumLayoutTest, ThreeRowsPutTheFirstInTheCentreTheSecondOnTheLeftAndTheThirdOnTheRight)
{
    const std::vector<PodiumColumn> columns = layout.Compute({{1, "Camille", 195}, {1, "Louis", 195}, {3, "Inès", 20}});

    ASSERT_EQ(columns.size(), 3u);
    EXPECT_EQ(columns[0].name, "Louis");
    EXPECT_EQ(columns[0].x, 12);
    EXPECT_EQ(columns[0].stepHeight, 88);
    EXPECT_FALSE(columns[0].crowned);
    EXPECT_EQ(columns[1].name, "Camille");
    EXPECT_EQ(columns[1].x, 274);
    EXPECT_EQ(columns[1].stepHeight, 128);
    EXPECT_TRUE(columns[1].crowned);
    EXPECT_EQ(columns[2].name, "Inès");
    EXPECT_EQ(columns[2].x, 536);
    EXPECT_EQ(columns[2].stepHeight, 60);
    EXPECT_FALSE(columns[2].crowned);
    EXPECT_EQ(columns[0].rank, "1");
    EXPECT_EQ(columns[1].rank, "1");
    EXPECT_EQ(columns[2].rank, "3");
}

// Moins de trois lignes (CA-4) : la colonne de droite reste vide, ni marche ni texte.
TEST_F(PodiumLayoutTest, TwoRowsLeaveTheRightColumnEmpty)
{
    const std::vector<PodiumColumn> columns = layout.Compute({{1, "Camille", 195}, {2, "Louis", 120}});

    ASSERT_EQ(columns.size(), 2u);
    EXPECT_EQ(columns[0].name, "Louis");
    EXPECT_EQ(columns[0].x, 12);
    EXPECT_EQ(columns[1].name, "Camille");
    EXPECT_EQ(columns[1].x, 274);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
