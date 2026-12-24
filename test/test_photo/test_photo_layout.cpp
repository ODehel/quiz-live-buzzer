#include <gtest/gtest.h>
#include "PhotoLayout.h"

// US-FW-020 CA-9 : la photo est recadrée au centre (cover) dans 764 × 400 px, sous le bandeau du haut, avec un cadre blanc.
namespace
{
constexpr int ScreenWidth = 800;
constexpr int ScreenHeight = 480;
}

TEST(PhotoLayoutTest, CentersTheFrameOf764By400PixelsUnderTheTopBar)
{
    const PhotoPlacement placement = PhotoLayout::For(JpegSize{764, 400}, ScreenWidth, ScreenHeight);

    EXPECT_EQ(18, placement.frameX);
    EXPECT_EQ(70, placement.frameY);
    EXPECT_EQ(764, placement.frameWidth);
    EXPECT_EQ(400, placement.frameHeight);
}

TEST(PhotoLayoutTest, KeepsAWhiteBorderAroundThePhoto)
{
    const PhotoPlacement placement = PhotoLayout::For(JpegSize{764, 400}, ScreenWidth, ScreenHeight);

    EXPECT_EQ(2, PhotoLayout::BorderWidth);
    EXPECT_EQ(placement.frameX + PhotoLayout::BorderWidth, placement.windowX);
    EXPECT_EQ(placement.frameY + PhotoLayout::BorderWidth, placement.windowY);
    EXPECT_EQ(764 - 2 * PhotoLayout::BorderWidth, placement.windowWidth);
    EXPECT_EQ(400 - 2 * PhotoLayout::BorderWidth, placement.windowHeight);
}

TEST(PhotoLayoutTest, ScalesAPhotoOfTheWindowRatioWithoutCropping)
{
    const PhotoPlacement placement = PhotoLayout::For(JpegSize{1520, 792}, ScreenWidth, ScreenHeight);

    EXPECT_FLOAT_EQ(0.5f, placement.scale);
    EXPECT_EQ(placement.windowX, placement.originX);
    EXPECT_EQ(placement.windowY, placement.originY);
}

TEST(PhotoLayoutTest, CropsTheSidesOfAPhotoWiderThanTheWindow)
{
    // 3000 × 1000 : la hauteur remplit la fenêtre (396 px), 1188 px de large, 214 px rognés de chaque côté.
    const PhotoPlacement placement = PhotoLayout::For(JpegSize{3000, 1000}, ScreenWidth, ScreenHeight);

    EXPECT_FLOAT_EQ(0.396f, placement.scale);
    EXPECT_EQ(placement.windowX + (760 - 1188) / 2, placement.originX);
    EXPECT_EQ(placement.windowY, placement.originY);
}

TEST(PhotoLayoutTest, CropsTheTopAndBottomOfAPhotoTallerThanTheWindow)
{
    // 3024 × 4032 (portrait) : la largeur remplit la fenêtre (760 px), 1013 px de haut, rognés au centre.
    const PhotoPlacement placement = PhotoLayout::For(JpegSize{3024, 4032}, ScreenWidth, ScreenHeight);

    EXPECT_NEAR(760.0f / 3024.0f, placement.scale, 0.0001f);
    EXPECT_EQ(placement.windowX, placement.originX);
    EXPECT_EQ(placement.windowY + (396 - 1013) / 2, placement.originY);
}

TEST(PhotoLayoutTest, EnlargesAPhotoSmallerThanTheWindow)
{
    const PhotoPlacement placement = PhotoLayout::For(JpegSize{380, 198}, ScreenWidth, ScreenHeight);

    EXPECT_FLOAT_EQ(2.0f, placement.scale);
}
