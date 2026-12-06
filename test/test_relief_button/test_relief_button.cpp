#include <gtest/gtest.h>
#include <algorithm>
#include "Palette.h"
#include "ReliefButton.h"
#include "ScreenModel.h"

// US-FW-012 CA-1, décision #129 S7 : le bouton rouge en relief de l'écran d'ouverture, du fond vers le dessus : l'ombre portée, l'anneau blanc, le disque rouge, le reflet.
TEST(ReliefButtonTest, ItIsMadeOfAShadowARingTheRedDiscAndTheHighlightInThatOrder)
{
    const std::array<ReliefButton::Circle, 4> layers = ReliefButton::Layers();

    EXPECT_EQ(layers[0].color, Palette::Mix(0x000000, Palette::Background, 35)); // `rgba(0, 0, 0, 0.35)` de la maquette sur le fond uni
    EXPECT_EQ(layers[1].color, Palette::White);
    EXPECT_EQ(layers[2].color, Palette::Red);
    EXPECT_EQ(layers[3].color, Palette::ButtonHighlight);
}

// Le disque garde les 60 px actuels (décision #128 Q2) ; l'anneau blanc le cerne de 5 px (0,9 u sur 10 u de la maquette, ramenés à 60 px) ; l'ombre est l'anneau décalé de 5 px vers le bas.
TEST(ReliefButtonTest, TheDiscKeepsItsCurrentSizeTheRingSurroundsItAndTheShadowIsTheRingDroppedDown)
{
    const std::array<ReliefButton::Circle, 4> layers = ReliefButton::Layers();

    EXPECT_EQ(layers[2].radius, 30);
    EXPECT_EQ(layers[2].dx, 0);
    EXPECT_EQ(layers[2].dy, 0);
    EXPECT_EQ(layers[1].radius, 35);
    EXPECT_EQ(layers[1].dx, 0);
    EXPECT_EQ(layers[1].dy, 0);
    EXPECT_EQ(layers[0].radius, 35);
    EXPECT_EQ(layers[0].dx, 0);
    EXPECT_EQ(layers[0].dy, 5);
}

// Le reflet de la maquette (`radial-gradient(circle at 35% 30%, #ff6a6a 0 18%, …)`) : un disque plein en haut à gauche du disque rouge, qu'il ne déborde pas.
TEST(ReliefButtonTest, TheHighlightIsAtTheUpperLeftOfTheDiscAndStaysInsideIt)
{
    const ReliefButton::Circle highlight = ReliefButton::Layers()[3];

    EXPECT_LT(highlight.dx, 0);
    EXPECT_LT(highlight.dy, 0);
    EXPECT_LT(highlight.dx * highlight.dx + highlight.dy * highlight.dy, (30 - highlight.radius) * (30 - highlight.radius));
}

// La hauteur du dessin va du haut de l'anneau au bas de l'ombre : 75 px, centrés dans le pied de 80 px (US-FW-012 CA-5), le centre du disque 3 px au-dessus du milieu du pied. Aucune couche ne sort du pied.
TEST(ReliefButtonTest, TheWholeDrawingIsCenteredInTheFooterAndStaysInsideIt)
{
    const int footerHeight = SpeedOpeningScreen::FooterHeight;
    const int centerY = ReliefButton::CenterYIn(footerHeight);

    EXPECT_EQ(ReliefButton::Height(), 75);
    EXPECT_EQ(centerY, 37);
    for (const ReliefButton::Circle &layer : ReliefButton::Layers())
    {
        EXPECT_GE(centerY + layer.dy - layer.radius, 0);
        EXPECT_LE(centerY + layer.dy + layer.radius, footerHeight);
    }
    EXPECT_EQ(centerY + ReliefButton::Layers()[0].dy + ReliefButton::Layers()[0].radius, footerHeight - 3); // l'ombre s'arrête 3 px au-dessus du bord bas du pied
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

// Né vert (mutant survivant de la revue : les inégalités ci-dessus laissaient passer -9, -12 ou 9 changés d'un cran) : la position et le rayon du reflet, choix de session figés.
TEST(ReliefButtonTest, TheHighlightIsAtMinusNineAndMinusTwelveWithARadiusOfNine)
{
    const ReliefButton::Circle highlight = ReliefButton::Layers()[3];

    EXPECT_EQ(highlight.dx, -9);
    EXPECT_EQ(highlight.dy, -12);
    EXPECT_EQ(highlight.radius, 9);
}
