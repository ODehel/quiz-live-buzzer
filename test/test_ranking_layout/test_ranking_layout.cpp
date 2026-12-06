#include <gtest/gtest.h>
#include <iterator>
#include <string>
#include <vector>
#include "FontMetrics.h"
#include "Palette.h"
#include "ProportionalTextMeasurer.h"
#include "RankingLayout.h"
#include "../fixtures/OswaldRegular30Advances.h"

// Le classement intermédiaire de US-FW-017 (CA-3, CA-4, géométrie) sur les largeurs réelles d'Oswald 30 px, la police des lignes (taille 2 de `GfxScreen`).
// Copie de la fabrique de `test_podium_layout` (dette « Largeurs de test copiées de la police »).
static ProportionalTextMeasurer Oswald30()
{
    std::vector<std::pair<uint32_t, int>> extras;
    for (size_t i = 0; i < std::size(OswaldRegular30ExtraCodes); ++i)
        extras.emplace_back(OswaldRegular30ExtraCodes[i], OswaldRegular30ExtraAdvances[i]);
    return ProportionalTextMeasurer({FontMetrics((OswaldRegular30YAdvance * 100 + 50) / 100, std::vector<int>(std::begin(OswaldRegular30Advances), std::end(OswaldRegular30Advances)), extras)});
}

class RankingLayoutTest : public ::testing::Test
{
protected:
    ProportionalTextMeasurer measurer = Oswald30();
    RankingLayout layout{measurer, 0};
};

// Géométrie (US-FW-017, `mockup.css` à 8 px l'unité) : la ligne de 776 px à x 12 (marges de 12 px), 50 px de haut, la première à y 128 ; dedans, le remplissage de 16 px, le cercle de 34 px, un écart de 16 px, puis le nom ;
// le score est aligné à droite, à 16 px du bord de la ligne.
TEST_F(RankingLayoutTest, ASingleRowIsTheBoxOf776x50PixelsAtY128WithItsCircleItsNameAndItsScore)
{
    const std::vector<RankingRowBox> rows = layout.Compute(RankingScreen{"Classement provisoire", {{1, "Alice", 135}}});

    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows[0].x, 12);
    EXPECT_EQ(rows[0].top, 128);
    EXPECT_EQ(rows[0].width, 776);
    EXPECT_EQ(rows[0].height, 50);
    EXPECT_EQ(rows[0].circleCenterX, 45); // 12 + 16 + 17
    EXPECT_EQ(rows[0].circleCenterY, 153); // 128 + 25
    EXPECT_EQ(rows[0].nameX, 78);          // 12 + 16 + 34 + 16
    EXPECT_EQ(rows[0].scoreRight, 772);    // 12 + 776 - 16
    EXPECT_EQ(rows[0].rank, "1");
    EXPECT_EQ(rows[0].name, "Alice");
    EXPECT_EQ(rows[0].score, "135 pts");
}

// Les lignes sont empilées dans l'ordre reçu, à 6 px d'écart (0,8 u) : 128, 184, 240.
TEST_F(RankingLayoutTest, TheRowsAreStackedInTheOrderReceivedSixPixelsApart)
{
    const std::vector<RankingRowBox> rows = layout.Compute(RankingScreen{"Classement provisoire", {{1, "Alice", 135}, {2, "Bob", 120}, {3, "Chloé", 95}}});

    ASSERT_EQ(rows.size(), 3u);
    EXPECT_EQ(rows[0].top, 128);
    EXPECT_EQ(rows[1].top, 184);
    EXPECT_EQ(rows[2].top, 240);
    EXPECT_EQ(rows[1].circleCenterY, 209);
    EXPECT_EQ(rows[2].name, "Chloé");
}

// US-FW-017 CA-3 : le cercle est or `#ffd23f`, argent `#d9dcec` ou orange `#ff9a2e` selon la place d'arrivée dans le classement reçu, pas selon le rang du hub (ici une égalité, 1, 1, 3) ; le rang est en encre `#1b1058`.
TEST_F(RankingLayoutTest, TheCirclesAreGoldSilverAndOrangeByPlaceNotByRankWithTheRankInInk)
{
    const std::vector<RankingRowBox> rows = layout.Compute(RankingScreen{"Classement provisoire", {{1, "Alice", 135}, {1, "Bob", 135}, {3, "Chloé", 95}}});

    ASSERT_EQ(rows.size(), 3u);
    EXPECT_EQ(rows[0].circleColor, Palette::Gold);
    EXPECT_EQ(rows[1].circleColor, Palette::Silver);
    EXPECT_EQ(rows[2].circleColor, Palette::Orange);
    EXPECT_EQ(rows[0].rankColor, Palette::Ink);
    EXPECT_EQ(rows[1].rankColor, Palette::Ink);
    EXPECT_EQ(rows[2].rankColor, Palette::Ink);
    EXPECT_EQ(rows[0].rank, "1");
    EXPECT_EQ(rows[1].rank, "1");
    EXPECT_EQ(rows[2].rank, "3");
}

// US-FW-017 CA-4 : la ligne du buzzer, sous les trois premières, au même écart de 6 px (296), dans le même style mais au cercle neutre (blanc à 22 % sur le fond, `.pos`), le rang du hub en blanc ; ni or, ni argent, ni orange.
TEST_F(RankingLayoutTest, TheRowOfTheBuzzerComesLastWithANeutralCircle)
{
    const std::vector<RankingRowBox> rows = layout.Compute(RankingScreen{"Classement provisoire", {{1, "Alice", 135}, {2, "Bob", 120}, {3, "Chloé", 95}}, PodiumRow{5, "Emma", 10}});

    ASSERT_EQ(rows.size(), 4u);
    EXPECT_EQ(rows[3].top, 296);
    EXPECT_EQ(rows[3].circleCenterY, 321);
    EXPECT_EQ(rows[3].rank, "5");
    EXPECT_EQ(rows[3].name, "Emma");
    EXPECT_EQ(rows[3].score, "10 pts");
    EXPECT_EQ(rows[3].circleColor, Palette::Mix(Palette::White, Palette::Background, 22));
    EXPECT_EQ(rows[3].rankColor, Palette::White);
}

// US-FW-017 CA-3 (colonne du nom : 800 - 2 x 12 - 2 x 16 - 34 - 2 x 16 - 112 = 566 px, mesures d'Oswald 30 px) : un nom qui tient est rendu entier (« Camille » 81 px, 27 caractères 310 px, 50 caractères 551 px) ;
// un nom plus large est tronqué par « … » selon les largeurs réelles (55 caractères : 620 px, tronqué à 565 px ; 40 « W » : 880 px, 24 « W » et « … » à 545 px).
class NameColumnTest : public ::testing::TestWithParam<std::pair<std::string, std::string>>
{
};

TEST_P(NameColumnTest, IsTheNameAsItFitsInTheColumnOf566Pixels)
{
    ProportionalTextMeasurer measurer = Oswald30();
    RankingLayout layout{measurer, 0};

    const std::vector<RankingRowBox> rows = layout.Compute(RankingScreen{"Classement provisoire", {{1, GetParam().first, 10}}});

    ASSERT_EQ(rows.size(), 1u);
    EXPECT_EQ(rows[0].name, GetParam().second);
    EXPECT_LE(measurer.Width(rows[0].name, 0), 566);
}

INSTANTIATE_TEST_SUITE_P(
    WholeAndEllipsized,
    NameColumnTest,
    ::testing::Values(
        std::make_pair(std::string{"Camille"}, std::string{"Camille"}),
        std::make_pair(std::string{"Jean-Baptiste Dupont-Martin"}, std::string{"Jean-Baptiste Dupont-Martin"}),
        std::make_pair(std::string{"Marie-Charlotte de la Tour d'Auvergne-Lauragais V."}, std::string{"Marie-Charlotte de la Tour d'Auvergne-Lauragais V."}),
        std::make_pair(std::string{"Marie-Charlotte de la Tour d'Auvergne-Lauragais-Duponts"}, std::string{"Marie-Charlotte de la Tour d'Auvergne-Lauragais-D…"}),
        std::make_pair(std::string(40, 'W'), std::string(24, 'W') + "…")));

// US-FW-017 CA-9 : trois lignes au plus, plus celle du buzzer. Une quatrième ligne d'un modèle n'est pas dessinée (les trois couleurs de place sont les seules) ; la ligne du buzzer, elle, reste.
TEST_F(RankingLayoutTest, OnlyThreeRowsAreLaidOutPlusTheRowOfTheBuzzer)
{
    const std::vector<RankingRowBox> rows = layout.Compute(RankingScreen{"Classement provisoire", {{1, "Alice", 4}, {2, "Bob", 3}, {3, "Chloé", 2}, {4, "David", 1}}, PodiumRow{5, "Emma", 0}});

    ASSERT_EQ(rows.size(), 4u);
    EXPECT_EQ(rows[2].name, "Chloé");
    EXPECT_EQ(rows[3].name, "Emma");
    EXPECT_EQ(rows[3].top, 296);
}
