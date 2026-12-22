#include <gtest/gtest.h>
#include "ZoneGrid.h"

TEST(ZoneGridTest, TheGridHoldsFourZonesALetterEach)
{
    EXPECT_EQ(ZoneGrid::ZoneCount, 4u);
}

TEST(ZoneGridTest, ZoneAIsTheTopLeftQuarterOfTheArea)
{
    ZoneGrid grid(800, 0, 480);

    ZoneRect zone = grid.At(0);

    EXPECT_EQ(zone.x, 0);
    EXPECT_EQ(zone.y, 0);
    EXPECT_EQ(zone.width, 400);
    EXPECT_EQ(zone.height, 240);
}

TEST(ZoneGridTest, ZoneBIsTheTopRightQuarterOfTheArea)
{
    ZoneGrid grid(800, 0, 480);

    ZoneRect zone = grid.At(1);

    EXPECT_EQ(zone.x, 400);
    EXPECT_EQ(zone.y, 0);
    EXPECT_EQ(zone.width, 400);
    EXPECT_EQ(zone.height, 240);
}

TEST(ZoneGridTest, ZoneCIsTheBottomLeftQuarterOfTheArea)
{
    ZoneGrid grid(800, 0, 480);

    ZoneRect zone = grid.At(2);

    EXPECT_EQ(zone.x, 0);
    EXPECT_EQ(zone.y, 240);
    EXPECT_EQ(zone.width, 400);
    EXPECT_EQ(zone.height, 240);
}

TEST(ZoneGridTest, ZonesBelowABannerStartAtItsBottomAndShareTheRemainingHeight)
{
    ZoneGrid grid(800, 120, 360);

    ZoneRect zone = grid.At(3);

    EXPECT_EQ(zone.x, 400);
    EXPECT_EQ(zone.y, 300);
    EXPECT_EQ(zone.width, 400);
    EXPECT_EQ(zone.height, 180);
}

TEST(ZoneGridTest, ZoneDIsTheBottomRightQuarterOfTheArea)
{
    ZoneGrid grid(800, 0, 480);

    ZoneRect zone = grid.At(3);

    EXPECT_EQ(zone.x, 400);
    EXPECT_EQ(zone.y, 240);
    EXPECT_EQ(zone.width, 400);
    EXPECT_EQ(zone.height, 240);
}

// Les zones d'une question et celles de son résultat sont les mêmes (US-FW-011 CA-4, US-FW-013 CA-5) : sous le bandeau du haut (60 px) et l'en-tête (60 px), la bande de 800 × 360 px
// donne quatre zones de 400 × 180 px ; le cadre blanc de chacune est en retrait de 2 px (US-FW-008 CA-13), donc utile 396 × 176 px.
TEST(ZoneGridTest, TheFrameOfAZoneIsInsetBy2PixelsOnEverySide)
{
    ZoneGrid grid(800, 120, 360);

    ZoneRect frame = grid.FrameAt(3);

    EXPECT_EQ(frame.x, 402);
    EXPECT_EQ(frame.y, 302);
    EXPECT_EQ(frame.width, 396);
    EXPECT_EQ(frame.height, 176);
}

// US-FW-011 CA-10, US-FW-013 CA-4, charte § 3 : le cadre du choix du joueur est de 6 px et touche le trait du cadre de la zone par l'intérieur (le trait de 1 px du cadre blanc reste visible).
TEST(ZoneGridTest, TheFrameOfTheChoiceIs6PixelsThickJustInsideTheFrameOfTheZone)
{
    ZoneGrid grid(800, 120, 360);

    ZoneRect choiceFrame = grid.ChoiceFrameAt(2);

    EXPECT_EQ(ZoneGrid::ChoiceFrameStroke, 6);
    EXPECT_EQ(choiceFrame.x, 3);
    EXPECT_EQ(choiceFrame.y, 303);
    EXPECT_EQ(choiceFrame.width, 394);
    EXPECT_EQ(choiceFrame.height, 174);
}

// US-FW-011 CA-10, maquette `.card .tag` : l'étiquette « Ton choix » est une pilule de 36 px de haut (celle de la maquette, 34 px, à la plus petite police embarquée) à cheval sur le bord haut de la carte (centrée sur lui, donc 18 px au-dessus ; la pilule de 40 px recouvrait 80 px d'encre de l'en-tête « Bonne réponse : A · Votre réponse : A »), à 16 px du bord droit de la carte ;
// sa largeur est celle du libellé et de 11 px de marge de chaque côté.
TEST(ZoneGridTest, TheChoiceTagStraddlesTheTopEdgeOfTheCardOnItsRightSide)
{
    ZoneGrid grid(800, 120, 360);

    ZoneRect tag = grid.ChoiceTagAt(1, 100);

    EXPECT_EQ(tag.width, 122);
    EXPECT_EQ(tag.height, 36);
    EXPECT_EQ(tag.x + tag.width, 798 - 16);
    EXPECT_EQ(tag.y + tag.height / 2, 122);
}

// La même géométrie pour les quatre cartes : seule la position de la carte change (la pilule des cartes du bas déborde sur la carte du dessus).
TEST(ZoneGridTest, TheChoiceTagOfTheCardsOfTheBottomRowOverlapsTheCardAbove)
{
    ZoneGrid grid(800, 120, 360);

    const ZoneRect above = grid.ChoiceTagAt(0, 100);
    const ZoneRect below = grid.ChoiceTagAt(2, 100);

    EXPECT_EQ(below.y - above.y, 180);
    EXPECT_EQ(below.x, above.x);
    EXPECT_EQ(ZoneGrid::ChoiceTagOverhang, 18);
    EXPECT_LT(below.y, grid.FrameAt(0).y + grid.FrameAt(0).height);
}

// Deux rectangles se touchent s'ils ont au moins un pixel commun : bord à bord, ils n'en ont aucun.
struct Neighbour
{
    const char *name;
    ZoneRect rect;
    bool intersects;
};

class ZoneRectIntersectionTest : public ::testing::TestWithParam<Neighbour>
{
};

TEST_P(ZoneRectIntersectionTest, TwoRectanglesIntersectWhenTheyShareAPixel)
{
    const ZoneRect rect{100, 50, 20, 10}; // x 100 à 119, y 50 à 59

    EXPECT_EQ(rect.Intersects(GetParam().rect), GetParam().intersects);
    EXPECT_EQ(GetParam().rect.Intersects(rect), GetParam().intersects);
}

INSTANTIATE_TEST_SUITE_P(BothSidesOfEveryEdge, ZoneRectIntersectionTest,
                         ::testing::Values(Neighbour{"LastColumn", {119, 50, 5, 10}, true}, Neighbour{"RightOfIt", {120, 50, 5, 10}, false},
                                           Neighbour{"LastRow", {100, 59, 20, 5}, true}, Neighbour{"BelowIt", {100, 60, 20, 5}, false},
                                           Neighbour{"Inside", {105, 52, 2, 2}, true}),
                         [](const ::testing::TestParamInfo<Neighbour> &info) { return info.param.name; });

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}