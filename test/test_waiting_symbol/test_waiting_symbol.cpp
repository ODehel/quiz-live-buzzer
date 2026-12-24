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

// US-FW-020 CA-2, décision #256 : le haut-parleur de « Écoute bien ! » (`pre-02-sound.html`, viewBox 120 x 36, centre de l'anneau en (60 ; 18)) à l'échelle 3,8 px par unité (l'anneau de la maquette, rayon 15,5 u, fait les 128 px de `Ring::Diameter`).
// Le caisson et le cône sont `M51 15.5H55L61 11V25L55 20.5H51Z`, les ondes `M64.5 14.5Q67 18 64.5 21.5` et `M67.5 12Q72 18 67.5 24` (départ, milieu de la courbe, arrivée).
TEST(SpeakerSymbolTest, TheBodyIsTheBoxAndTheConeOfTheMockupScaledToTheRing)
{
    EXPECT_EQ(WaitingSymbol::Speaker::Box[0], (WaitingSymbol::Point{-34, -10})); // (51 - 60 ; 15,5 - 18) u
    EXPECT_EQ(WaitingSymbol::Speaker::Box[1], (WaitingSymbol::Point{-19, 10}));  // (55 - 60 ; 20,5 - 18) u
    EXPECT_EQ(WaitingSymbol::Speaker::Cone[0], (WaitingSymbol::Point{-19, -10}));
    EXPECT_EQ(WaitingSymbol::Speaker::Cone[1], (WaitingSymbol::Point{4, -27})); // (61 - 60 ; 11 - 18) u : le haut du cône
    EXPECT_EQ(WaitingSymbol::Speaker::Cone[2], (WaitingSymbol::Point{4, 27}));  // (61 - 60 ; 25 - 18) u : le bas du cône
    EXPECT_EQ(WaitingSymbol::Speaker::Cone[3], (WaitingSymbol::Point{-19, 10}));
}

TEST(SpeakerSymbolTest, TheTwoWavesAreTheArcsOfTheMockupScaledToTheRing)
{
    EXPECT_EQ(WaitingSymbol::Speaker::WaveStroke, 8); // 2 u * 3,8
    EXPECT_EQ(WaitingSymbol::Speaker::Waves[0], (std::array<WaitingSymbol::Point, 3>{{{17, -13}, {22, 0}, {17, 13}}})); // (4,5 ; -3,5) u, le milieu de la courbe (5,75 ; 0) u, (4,5 ; 3,5) u
    EXPECT_EQ(WaitingSymbol::Speaker::Waves[1], (std::array<WaitingSymbol::Point, 3>{{{28, -23}, {37, 0}, {28, 23}}})); // (7,5 ; -6) u, (9,75 ; 0) u, (7,5 ; 6) u
}

// Né vert (contrat) : le haut-parleur ne mord pas l'anneau, dont le vide intérieur a un rayon de 55 px ; chaque point plus le demi-trait qui l'arrondit y tient.
TEST(SpeakerSymbolTest, EveryPointWithHalfItsStrokeStaysInsideTheRing)
{
    for (const WaitingSymbol::Point &point : WaitingSymbol::Speaker::Box)
        EXPECT_LE(std::hypot(point.x, point.y) + WaitingSymbol::Speaker::BodyStroke / 2.0, Ring::InnerRadius);
    for (const WaitingSymbol::Point &point : WaitingSymbol::Speaker::Cone)
        EXPECT_LE(std::hypot(point.x, point.y) + WaitingSymbol::Speaker::BodyStroke / 2.0, Ring::InnerRadius);
    for (const std::array<WaitingSymbol::Point, 3> &wave : WaitingSymbol::Speaker::Waves)
        for (const WaitingSymbol::Point &point : wave)
            EXPECT_LE(std::hypot(point.x, point.y) + WaitingSymbol::Speaker::WaveStroke / 2.0, Ring::InnerRadius);
}

// Le haut-parleur n'est pas un tracé de trois points : `ShapeOf` n'en dessine rien (trait nul, ligne ouverte), `GfxScreen::DrawSymbolOf` l'aiguille vers `Speaker`.
TEST(SpeakerSymbolTest, IsNotAThreePointShape)
{
    WaitingSymbol::Kind kind = WaitingSymbol::Kind::Speaker; // pas `const` : une constante serait évaluée à la compilation et la couverture ne verrait pas la ligne
    const WaitingSymbol::Shape none = WaitingSymbol::ShapeOf(kind);

    EXPECT_FALSE(none.filled);
    EXPECT_EQ(none.strokeWidth, 0);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
