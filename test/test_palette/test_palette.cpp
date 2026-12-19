#include <gtest/gtest.h>
#include "Palette.h"

// Les valeurs de `docs/specs/JALON-ecrans-des-maquettes.md` §3 et §5 (décisions #128 et #129), en RVB 888.
TEST(PaletteTest, TheSolidColorsAreThoseOfTheMockup)
{
    EXPECT_EQ(Palette::Background, 0x5228D4u);
    EXPECT_EQ(Palette::TopBar, 0x25107Fu);
    EXPECT_EQ(Palette::Header, 0x4A27D6u);
    EXPECT_EQ(Palette::White, 0xFFFFFFu);
    EXPECT_EQ(Palette::Gold, 0xFFD23Fu);
    EXPECT_EQ(Palette::Lavender, 0xD9CCFFu);
    EXPECT_EQ(Palette::Red, 0xE8174Fu);
    EXPECT_EQ(Palette::Pink, 0xFF8FA6u);
    EXPECT_EQ(Palette::Silver, 0xD9DCECu);
    EXPECT_EQ(Palette::Orange, 0xFF9A2Eu);
    EXPECT_EQ(Palette::Ink, 0x1B1058u);
    EXPECT_EQ(Palette::ButtonHighlight, 0xFF6A6Au);
}

TEST(PaletteTest, AMixOfZeroPercentIsTheBackgroundAndOfOneHundredPercentIsTheForeground)
{
    EXPECT_EQ(Palette::Mix(Palette::White, Palette::Background, 0), Palette::Background);
    EXPECT_EQ(Palette::Mix(Palette::White, Palette::Background, 100), Palette::White);
}

// Les canaux se mélangent un à un, arrondis au plus proche : blanc à 40 % sur `#5228d4` donne R 0,4 x 255 + 0,6 x 82 = 151,2 -> 0x97,
// G 0,4 x 255 + 0,6 x 40 = 126 -> 0x7E, B 0,4 x 255 + 0,6 x 212 = 229,2 -> 0xE5.
TEST(PaletteTest, WhiteAtFortyPercentOnTheBackgroundIsTheDimmedWhiteOfTheSpec)
{
    EXPECT_EQ(Palette::Mix(Palette::White, Palette::Background, 40), 0x977EE5u);
}

// Rose à 55 % sur le bandeau du haut : R 0,55 x 255 + 0,45 x 37 = 156,9 -> 0x9D, G 85,85 -> 0x56, B 148,45 -> 0x94 (US-FW-009 CA-8).
// Le classement intermédiaire (US-FW-017 CA-3, CA-4) : le fond d'une ligne, blanc à 14 % sur `#5228d4` : R 0,14 x 255 + 0,86 x 82 = 106,2 -> 0x6A, G 0,14 x 255 + 0,86 x 40 = 70,1 -> 0x46, B 0,14 x 255 + 0,86 x 212 = 218 -> 0xDA ;
// le cercle neutre, blanc à 22 % : R 0,22 x 255 + 0,78 x 82 = 120,1 -> 0x78, G 0,22 x 255 + 0,78 x 40 = 87,3 -> 0x57, B 0,22 x 255 + 0,78 x 212 = 221,46 -> 0xDD.
TEST(PaletteTest, TheRankingRowAndTheNeutralCircleAreWhiteAtFourteenAndTwentyTwoPercentOnTheBackground)
{
    EXPECT_EQ(Palette::RankingRow, 0x6A46DAu);
    EXPECT_EQ(Palette::NeutralCircle, 0x7857DDu);
}

TEST(PaletteTest, PinkAtFiftyFivePercentOnTheTopBarIsTheWaveColorOfTheSpec)
{
    EXPECT_EQ(Palette::Mix(Palette::Pink, Palette::TopBar, 55), 0x9D5694u);
}

// Une seule opacité (0,4, décision #129 S4), sur le fond uni : une seule valeur par teinte.
struct DimmedCase
{
    uint32_t color;
    uint32_t expected;
};

class DimmedTest : public ::testing::TestWithParam<DimmedCase>
{
};

TEST_P(DimmedTest, EveryColorIsMixedAtFortyPercentOnTheBackground)
{
    EXPECT_EQ(Palette::Dimmed(GetParam().color), GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(
    ColorsThatTheScreensDim,
    DimmedTest,
    ::testing::Values(DimmedCase{Palette::White, 0x977EE5u},
                      DimmedCase{Palette::Gold, 0x976C98u},
                      DimmedCase{Palette::Ink, 0x3C1EA2u},
                      DimmedCase{Palette::Silver, 0x8870DEu},
                      DimmedCase{Palette::Orange, 0x975692u}));

// Un écran vivant garde ses teintes, l'écran de coupure les estompe : un seul endroit choisit.
TEST(PaletteTest, ADimmedIfColorIsUntouchedOnALiveScreenAndDimmedOnTheConnectionLostScreen)
{
    EXPECT_EQ(Palette::DimmedIf(Palette::Gold, false), Palette::Gold);
    EXPECT_EQ(Palette::DimmedIf(Palette::White, true), 0x977EE5u);
}

TEST(PaletteTest, ThereAreThreePlaces)
{
    EXPECT_EQ(Palette::PlaceCount, 3u);
}

// Les dix couleurs du joueur de la charte (`docs/design/CHARTE-GRAPHIQUE.md` § 3, `--buzzer-1` à `--buzzer-10`), dans l'ordre des comptes `quiz_buzzer_01` à `quiz_buzzer_10` (US-FW-009 CA-9).
TEST(PaletteTest, TheTenPlayerColorsAreThoseOfTheCharterInTheOrderOfTheAccounts)
{
    const std::array<uint32_t, 10> charter = {0x4DD4E8u, 0x5B8DEFu, 0x9D6BFFu, 0xFF4D8Fu, 0xFF7A59u, 0xFBBF24u, 0xA3E635u, 0x4ADE80u, 0x34D399u, 0x7C5CF5u};

    EXPECT_EQ(Palette::PlayerColors, charter);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
