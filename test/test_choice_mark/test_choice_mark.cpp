#include <gtest/gtest.h>
#include <optional>
#include "ChoiceMark.h"
#include "Contrast.h"
#include "Palette.h"

// US-FW-011 CA-10 (charte § 3) : le rapport de contraste WCAG, de 1 (même couleur) à 21 (noir sur blanc), dans les deux sens.
TEST(ContrastTest, TheRatioOfBlackOnWhiteIs21AndOfAColourOnItselfIs1)
{
    EXPECT_NEAR(Contrast::Ratio(0x000000, 0xFFFFFF), 21.0, 0.001);
    EXPECT_NEAR(Contrast::Ratio(0xFFFFFF, 0x000000), 21.0, 0.001);
    EXPECT_NEAR(Contrast::Ratio(Palette::Gold, Palette::Gold), 1.0, 0.001);
}

// Les valeurs de la charte § 3 (mesurées : encre sur la couleur 3 = 4,7, sur la couleur 10 = 3,7) et celles de la page des couleurs du joueur.
TEST(ContrastTest, TheInkOnTheThirdColourIs4Point7AndOnTheTenthColourIs3Point7)
{
    EXPECT_NEAR(Contrast::Ratio(Palette::Ink, Palette::PlayerColors[2]), 4.7, 0.05);
    EXPECT_NEAR(Contrast::Ratio(Palette::Ink, Palette::PlayerColors[9]), 3.7, 0.05);
}

// Un seul des deux, l'encre ou le blanc, contraste le plus avec le fond : le blanc sur la couleur 10, l'encre sur les neuf autres.
TEST(ChoiceMarkTest, TheInkIsWhiteOnTheTenthColourAndTheDarkInkOnTheNineOthers)
{
    for (size_t number = 1; number <= 10; ++number)
    {
        const uint32_t color = Palette::PlayerColors[number - 1];
        const ChoiceMark mark = ChoiceMark::For(color);
        EXPECT_EQ(mark.color, color) << number;
        EXPECT_EQ(mark.ink, number == 10 ? Palette::White : Palette::Ink) << number;
        EXPECT_GE(Contrast::Ratio(mark.ink, mark.color), number == 10 ? 4.0 : 4.5) << number;
    }
}

// US-FW-009 CA-9 : sans couleur de joueur (compte hors de quiz_buzzer_01 à 10, jamais en partie), le cadre et l'étiquette sont blancs, l'encre foncée.
TEST(ChoiceMarkTest, WithoutAPlayerColourTheMarkIsWhiteWithTheDarkInk)
{
    const ChoiceMark mark = ChoiceMark::For(std::nullopt);

    EXPECT_EQ(mark.color, Palette::White);
    EXPECT_EQ(mark.ink, Palette::Ink);
}

// US-FW-011 CA-10, charte § 8 (on tutoie) : le libellé de l'étiquette est « Ton choix ».
TEST(ChoiceMarkTest, TheTagReadsTonChoix)
{
    EXPECT_STREQ(ChoiceMark::TagLabel, "Ton choix");
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
