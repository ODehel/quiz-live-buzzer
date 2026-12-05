#include <gtest/gtest.h>
#include <string>
#include "QuestionTitleLayout.h"
#include "TextLayout.h"
#include "../mocks/RealFonts.h"

namespace
{
// La dalle sous le bandeau du haut : 800 x 420 px, les polices réelles de `GfxScreen`.
constexpr int BandWidth = 800;
constexpr int BandHeight = 420;
constexpr int TitleAreaWidth = BandWidth - 2 * QuestionTitleLayout::TextMargin;                                                                  // 780 px
constexpr int TitleAreaHeight = BandHeight - 2 * QuestionTitleLayout::TextMargin - QuestionTitleLayout::PillHeight - QuestionTitleLayout::PillTitleGap; // 326 px

std::string Repeated(const std::string &character, int count)
{
    std::string text;
    for (int i = 0; i < count; ++i)
        text += character;
    return text;
}

// Un titre français réaliste de 243 caractères (US-005 CA-4, comme `test_text_layout`), en minuscules et tout en majuscules.
const std::string RealisticTitle =
    "Quel navigateur portugais, né à Sabrosa en 1480, a conduit la première expédition à faire le tour de "
    "la Terre pour le compte de l'Espagne, avant de mourir aux Philippines en 1521, sans jamais revoir "
    "Lisbonne ni les îles Moluques de ses rêves ?";
const std::string RealisticUppercaseTitle =
    "QUEL NAVIGATEUR PORTUGAIS, NÉ À SABROSA EN 1480, A CONDUIT LA PREMIÈRE EXPÉDITION À FAIRE LE TOUR DE "
    "LA TERRE POUR LE COMPTE DE L'ESPAGNE, AVANT DE MOURIR AUX PHILIPPINES EN 1521, SANS JAMAIS REVOIR "
    "LISBONNE NI LES ÎLES MOLUQUES DE SES RÊVES ?";

struct Fixture
{
    ProportionalTextMeasurer measurer = RealFonts::Three();
    QuestionTitleLayout layout{measurer, BandWidth, BandHeight};

    // Le bloc de lignes que `GfxScreen` dessine dans la zone du titre de `placement` (le même `TextLayout`, marge de 10 px retirée).
    int BlockHeight(const QuestionTitlePlacement &placement, const std::string &title) const
    {
        const TextLayout textLayout(measurer, placement.title.width - 2 * QuestionTitleLayout::TextMargin, placement.title.height - 2 * QuestionTitleLayout::TextMargin);
        const TextLines placed = textLayout.Compute(title);
        return static_cast<int>(placed.lines.size()) * measurer.LineHeight(placed.size);
    }
};
}

// Mesure de la tranche 2 (décision #129 S6) : sous la pastille de 50 px et son écart de 24 px, le titre dispose de 780 x 326 px (les 780 x 400 px de la dalle moins 74 px).
TEST(QuestionTitleLayoutTest, TheTitleAreaIs780By326Pixels)
{
    EXPECT_EQ(TitleAreaWidth, 780);
    EXPECT_EQ(TitleAreaHeight, 326);
    EXPECT_EQ(QuestionTitleLayout::PillHeight, 50);
    EXPECT_EQ(QuestionTitleLayout::PillTitleGap, 24);
}

// La pastille de la maquette (`.chip`) : le libellé en Oswald 30 px entre deux retraits de 20 px (2,5 u), centrée sur la largeur.
TEST(QuestionTitleLayoutTest, ThePillIsAsWideAsItsLabelPlusItsPaddingAndIsCenteredOnTheWidth)
{
    Fixture f;

    const QuestionTitlePlacement placement = f.layout.Place("Question 3", "Capitales");

    EXPECT_EQ(placement.pill.width, 116 + 2 * 20); // « Question 3 » mesure 116 px en Oswald 30 px
    EXPECT_EQ(placement.pill.height, 50);
    EXPECT_EQ(placement.pill.x, (BandWidth - placement.pill.width) / 2);
    EXPECT_EQ(placement.pillFontSize, 2);
}

TEST(QuestionTitleLayoutTest, ThePillGrowsWithAThreeDigitQuestionNumber)
{
    Fixture f;

    EXPECT_EQ(f.layout.Place("Question 100", "Capitales").pill.width, 145 + 2 * 20);
}

// Le groupe (pastille, écart, titre) est centré en hauteur dans la dalle, comme la maquette (`.center`) ; le titre est centré sous la pastille.
TEST(QuestionTitleLayoutTest, TheGroupOfThePillAndAOneLineTitleIsCenteredInTheHeight)
{
    Fixture f;
    const std::string title = "Quel fleuve traverse la ville de Nantes ?"; // une ligne en 48 px (64 px)

    const QuestionTitlePlacement placement = f.layout.Place("Question 3", title);

    const int group = 50 + 24 + 64;
    EXPECT_EQ(placement.pill.y, (BandHeight - group) / 2);
    EXPECT_EQ(placement.title.y + QuestionTitleLayout::TextMargin, placement.pill.y + 50 + 24);
    EXPECT_EQ(placement.title.x, 0);
    EXPECT_EQ(placement.title.width, BandWidth);
    EXPECT_EQ(f.BlockHeight(placement, title), 64);
}

// La zone donnée au dessin est celle du bloc : le dessin y retrouve la même taille de police et les mêmes lignes que la mesure.
TEST(QuestionTitleLayoutTest, TheTitleAreaGivenToTheDrawingChoosesTheSameFontAsTheTitleAreaOfTheMeasure)
{
    Fixture f;
    const TextLayout measured(f.measurer, TitleAreaWidth, TitleAreaHeight);

    for (const std::string &title : {RealisticTitle, RealisticUppercaseTitle, std::string("Capitales"), Repeated("W", 250)})
    {
        const QuestionTitlePlacement placement = f.layout.Place("Question 3", title);
        const TextLayout drawn(f.measurer, placement.title.width - 2 * QuestionTitleLayout::TextMargin, placement.title.height - 2 * QuestionTitleLayout::TextMargin);

        EXPECT_EQ(drawn.Compute(title).size, measured.Compute(title).size);
        EXPECT_EQ(drawn.Compute(title).lines, measured.Compute(title).lines);
    }
}

// US-FW-011 CA-1 : un titre de 250 caractères tient dans les 780 x 326 px sous la pastille. Réaliste (243 caractères, minuscules et majuscules : 5 et 6 lignes en 38 px) ou 250 `W` (8 lignes en 30 px),
// la pastille et le titre restent entièrement dans la dalle.
TEST(QuestionTitleLayoutTest, ATitleOf250CharactersFitsBelowThePillWithinTheBand)
{
    Fixture f;

    for (const std::string &title : {RealisticTitle, RealisticUppercaseTitle, Repeated("W", 250)})
    {
        const QuestionTitlePlacement placement = f.layout.Place("Question 100", title);

        EXPECT_LE(f.BlockHeight(placement, title), TitleAreaHeight);
        EXPECT_GE(placement.pill.y, 0);
        EXPECT_LE(placement.title.y + placement.title.height, BandHeight);
    }
}

// Le titre réaliste passe de 48 px (sur 780 x 400 px, avant la pastille) à 38 px : 5 lignes (250 px) dans les 326 px ; les 6 lignes de 48 px (384 px) ne tiennent plus.
TEST(QuestionTitleLayoutTest, TheRealisticTitleOf243CharactersIsDrawnInTheMiddleFontNextToThePill)
{
    Fixture f;

    const QuestionTitlePlacement placement = f.layout.Place("Question 3", RealisticTitle);

    EXPECT_EQ(f.BlockHeight(placement, RealisticTitle), 250);
}

// Constat reporté de US-FW-008 CA-7 (le débordement n'est pas rogné), figé tel que mesuré : 250 tirets cadratins ou `¼` font 10 lignes de 30 px (400 px), qui tenaient dans les 400 px de la dalle
// avant la pastille et dépassent maintenant de 74 px les 326 px du titre. Le groupe ne remonte pas sous le bandeau du haut (la pastille reste à y 0) : le bas du titre déborde de la dalle.
// Si la mise en page change, ces valeurs sont à revoir avec la spec, pas à réparer ici.
TEST(QuestionTitleLayoutPinnedFindingTest, TwoHundredFiftyEmDashesOverflowTheTitleAreaAndTheBottomOfTheBand)
{
    Fixture f;
    const std::string dashes = Repeated("—", 250);

    const QuestionTitlePlacement placement = f.layout.Place("Question 3", dashes);

    EXPECT_EQ(f.BlockHeight(placement, dashes), 400);
    EXPECT_EQ(placement.pill.y, 0);
    EXPECT_EQ(placement.title.y + QuestionTitleLayout::TextMargin + 400 - BandHeight, 54); // le bas du bloc, 54 px sous la dalle
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
