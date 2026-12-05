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

// US-FW-013 CA-4, décision #129 S2 : le cadre rouge de la réponse fausse du joueur est de 6 px et touche le trait du cadre de la zone par l'intérieur (le trait de 1 px du cadre blanc reste visible).
TEST(ZoneGridTest, TheRedFrameOfTheWrongAnswerIs6PixelsThickJustInsideTheFrameOfTheZone)
{
    ZoneGrid grid(800, 120, 360);

    ZoneRect redFrame = grid.WrongFrameAt(2);

    EXPECT_EQ(ZoneGrid::WrongFrameStroke, 6);
    EXPECT_EQ(redFrame.x, 3);
    EXPECT_EQ(redFrame.y, 303);
    EXPECT_EQ(redFrame.width, 394);
    EXPECT_EQ(redFrame.height, 174);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}