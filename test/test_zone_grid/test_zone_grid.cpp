#include <gtest/gtest.h>
#include "ZoneGrid.h"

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

// US-FW-013 CA-4 : le double cadre de la zone du joueur est un second cadre à 4 px à l'intérieur du premier (choix de session : 4 px d'après la spec, trait de 1 px comme le premier cadre).
TEST(ZoneGridTest, ThePlayerFrameIs4PixelsInsideTheFrameOfTheZone)
{
    ZoneGrid grid(800, 120, 360);

    ZoneRect playerFrame = grid.PlayerFrameAt(2);

    EXPECT_EQ(playerFrame.x, 6);
    EXPECT_EQ(playerFrame.y, 306);
    EXPECT_EQ(playerFrame.width, 388);
    EXPECT_EQ(playerFrame.height, 168);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}