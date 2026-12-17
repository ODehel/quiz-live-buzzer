#include <gtest/gtest.h>
#include "BoardPanel.h"
#include "ConfigurationLayout.h"
#include "TopBar.h"
#include "../mocks/RealFonts.h"

namespace
{
// La dalle sous le bandeau du haut : 800 x 420 px (y 60 à 480), les polices réelles de `GfxScreen` (taille 0 : Oswald 48 px).
constexpr int BandWidth = BoardPanel.width;
constexpr int BandHeight = BoardPanel.height - TopBar::Height;

void ExpectRect(const ZoneRect &rect, int x, int y, int width, int height)
{
    EXPECT_EQ(x, rect.x);
    EXPECT_EQ(y, rect.y);
    EXPECT_EQ(width, rect.width);
    EXPECT_EQ(height, rect.height);
}
}

// US-FW-022, géométrie : « Configuration » (235 px en Oswald 48), l'écart de 48 px et la carte de 288 px forment une ligne de 571 px, centrée sur 800 px : titre de x 114 à 349, carte de x 397 à 685 ;
// la carte de y 126 à 414 et le titre centré sur y 270 (dalle), soit 66 et 210 dans la bande qui commence à y 60. Le QR dans le carré de 248 px, à 20 px du bord de la carte : x 417, y 146 sur la dalle.
TEST(ConfigurationLayoutTest, CentersTheTitleAndTheCardOnOneRowUnderTheTopBar)
{
    const ProportionalTextMeasurer measurer = RealFonts::Three();
    const ConfigurationLayout layout(measurer, BandWidth, BandHeight);

    const ConfigurationPlacement placement = layout.Place("Configuration");

    EXPECT_EQ(114, placement.titleX);
    EXPECT_EQ(210, placement.titleCenterY);
    ExpectRect(placement.card, 397, 66, 288, 288);
    ExpectRect(placement.qr, 417, 86, 248, 248);
}

// La ligne suit la largeur mesurée du titre : un autre titre reste centré (marges gauche et droite égales au pixel près, l'arrondi), 48 px avant la carte.
TEST(ConfigurationLayoutTest, KeepsAnotherTitleCenteredWith48PixelsBeforeTheCard)
{
    const ProportionalTextMeasurer measurer = RealFonts::Three();
    const ConfigurationLayout layout(measurer, BandWidth, BandHeight);

    const ConfigurationPlacement placement = layout.Place("Wi-Fi");

    const int titleWidth = measurer.Width("Wi-Fi", 0);
    EXPECT_NEAR(placement.titleX, BandWidth - (placement.card.x + placement.card.width), 1);
    EXPECT_EQ(placement.titleX + titleWidth + 48, placement.card.x);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
