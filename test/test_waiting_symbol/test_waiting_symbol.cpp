#include <gtest/gtest.h>
#include <cmath>
#include "Ring.h"
#include "WaitingSymbol.h"

// US-FW-019 CA-8, décision #128 : l'horloge de D4 (`start-04-waiting-master.html`), dans l'anneau. Le tracé de la maquette (viewBox 36, centre 18 : `M18 9.5V18.5L24 22`, trait de 3 u, bouts ronds)
// est ramené à l'échelle 128/36 de l'anneau, comme le cadenas de « Connexion refusée » : les points sont relatifs au centre de l'anneau, arrondis au pixel.
TEST(WaitingSymbolTest, TheClockIsTheOpenPolylineOfTheMockupScaledToTheRing)
{
    const WaitingSymbol::Shape clock = WaitingSymbol::ShapeOf(WaitingSymbol::Kind::Clock);

    EXPECT_FALSE(clock.filled);
    EXPECT_EQ(clock.strokeWidth, 11); // 3 u * 128/36 = 10,7 px
    EXPECT_EQ(clock.points[0], (WaitingSymbol::Point{0, -30}));  // le haut de la grande aiguille : -8,5 u
    EXPECT_EQ(clock.points[1], (WaitingSymbol::Point{0, 2}));    // le pivot : 0,5 u sous le centre
    EXPECT_EQ(clock.points[2], (WaitingSymbol::Point{21, 14}));  // le bout de la petite aiguille : (6 u ; 4 u)
}

// US-FW-010 CA-4, décision #128 : le triangle de lecture de D3 (`start-03-resumed.html` : `M14.5 11.5L25 18L14.5 24.5Z`, plein, trait de 2 u et jointures rondes), à la même échelle 128/36.
TEST(WaitingSymbolTest, ThePlayTriangleIsTheFilledPolygonOfTheMockupScaledToTheRing)
{
    const WaitingSymbol::Shape play = WaitingSymbol::ShapeOf(WaitingSymbol::Kind::Play);

    EXPECT_TRUE(play.filled);
    EXPECT_EQ(play.strokeWidth, 7); // 2 u * 128/36 = 7,1 px
    EXPECT_EQ(play.points[0], (WaitingSymbol::Point{-12, -23})); // (-3,5 u ; -6,5 u)
    EXPECT_EQ(play.points[1], (WaitingSymbol::Point{25, 0}));    // la pointe : 7 u à droite du centre
    EXPECT_EQ(play.points[2], (WaitingSymbol::Point{-12, 23}));  // (-3,5 u ; 6,5 u)
}

// Né vert (contrat) : aucun symbole ne mord l'anneau, dont le vide intérieur a un rayon de 55 px (`Ring::InnerRadius` : anneau de 128 px, trait de 9 px) ; chaque point plus le demi-trait y tient.
class SymbolInsideTheRingTest : public ::testing::TestWithParam<WaitingSymbol::Kind>
{
};

TEST_P(SymbolInsideTheRingTest, EveryPointWithHalfTheStrokeStaysInsideTheRing)
{
    const WaitingSymbol::Shape shape = WaitingSymbol::ShapeOf(GetParam());

    for (const WaitingSymbol::Point &point : shape.points)
        EXPECT_LE(std::hypot(point.x, point.y) + shape.strokeWidth / 2.0, Ring::InnerRadius);
}

INSTANTIATE_TEST_SUITE_P(BothSymbols, SymbolInsideTheRingTest, ::testing::Values(WaitingSymbol::Kind::Clock, WaitingSymbol::Kind::Play));

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
