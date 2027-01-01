#include <gtest/gtest.h>
#include <iterator>
#include <optional>
#include <string>
#include <vector>
#include "FontMetrics.h"
#include "Palette.h"
#include "PodiumLayout.h"
#include "ProportionalTextMeasurer.h"
#include "ScreenModel.h"
#include "../fixtures/OswaldRegular30Advances.h"

// Le podium de US-FW-018 (CA-2 à CA-4) sur les largeurs réelles d'Oswald 30 px, la police des noms et des scores (taille 2 de `GfxScreen`).
// Copie de la fabrique de `test_text_layout` (dette « Largeurs de test copiées de la police »).
static ProportionalTextMeasurer Oswald30()
{
    std::vector<std::pair<uint32_t, int>> extras;
    for (size_t i = 0; i < std::size(OswaldRegular30ExtraCodes); ++i)
        extras.emplace_back(OswaldRegular30ExtraCodes[i], OswaldRegular30ExtraAdvances[i]);
    return ProportionalTextMeasurer({FontMetrics((OswaldRegular30YAdvance * 100 + 50) / 100, std::vector<int>(std::begin(OswaldRegular30Advances), std::end(OswaldRegular30Advances)), extras)});
}

class PodiumLayoutTest : public ::testing::Test
{
protected:
    ProportionalTextMeasurer measurer = Oswald30();
    PodiumLayout layout{measurer, 0};
};

TEST_F(PodiumLayoutTest, ASingleRowIsTheFirstStepAloneInTheCentreColumnWithItsCrown)
{
    const std::vector<PodiumColumn> columns = layout.Compute({{1, "Camille", 195}});

    ASSERT_EQ(columns.size(), 1u);
    EXPECT_EQ(columns[0].x, 274); // 12 + 250 + 12 : la colonne du milieu de la bande de 776 px
    EXPECT_EQ(columns[0].width, 250);
    EXPECT_EQ(columns[0].stepHeight, 128);
    EXPECT_EQ(columns[0].rank, "1");
    EXPECT_EQ(columns[0].name, "Camille");
    EXPECT_EQ(columns[0].score, "195 pts");
    EXPECT_TRUE(columns[0].crowned);
}

// US-FW-018 CA-9, décision #128 Q7 : la marche suit la place d'arrivée dans le classement reçu, pas la colonne ; or, argent `#d9dcec`, orange `#ff9a2e`.
TEST_F(PodiumLayoutTest, TheStepsAreGoldSilverAndOrangeByPlaceNotByColumn)
{
    const std::vector<PodiumColumn> columns = layout.Compute({{1, "Camille", 195}, {2, "Louis", 150}, {3, "Inès", 20}});

    ASSERT_EQ(columns.size(), 3u);
    EXPECT_EQ(columns[0].name, "Louis");
    EXPECT_EQ(columns[0].stepColor, Palette::Silver);
    EXPECT_EQ(columns[1].name, "Camille");
    EXPECT_EQ(columns[1].stepColor, Palette::Gold);
    EXPECT_EQ(columns[2].name, "Inès");
    EXPECT_EQ(columns[2].stepColor, Palette::Orange);
}

// Disposition (CA-3) : la première ligne reçue au centre, la deuxième à gauche, la troisième à droite, de la plus haute marche à la plus basse
// (128, 88 et 60 px). Les colonnes se rendent de gauche à droite. Le rang écrit est celui du hub : ici une égalité (1, 1, 3).
TEST_F(PodiumLayoutTest, ThreeRowsPutTheFirstInTheCentreTheSecondOnTheLeftAndTheThirdOnTheRight)
{
    const std::vector<PodiumColumn> columns = layout.Compute({{1, "Camille", 195}, {1, "Louis", 195}, {3, "Inès", 20}});

    ASSERT_EQ(columns.size(), 3u);
    EXPECT_EQ(columns[0].name, "Louis");
    EXPECT_EQ(columns[0].x, 12);
    EXPECT_EQ(columns[0].stepHeight, 88);
    EXPECT_FALSE(columns[0].crowned);
    EXPECT_EQ(columns[1].name, "Camille");
    EXPECT_EQ(columns[1].x, 274);
    EXPECT_EQ(columns[1].stepHeight, 128);
    EXPECT_TRUE(columns[1].crowned);
    EXPECT_EQ(columns[2].name, "Inès");
    EXPECT_EQ(columns[2].x, 536);
    EXPECT_EQ(columns[2].stepHeight, 60);
    EXPECT_FALSE(columns[2].crowned);
    EXPECT_EQ(columns[0].rank, "1");
    EXPECT_EQ(columns[1].rank, "1");
    EXPECT_EQ(columns[2].rank, "3");
}

// Moins de trois lignes (CA-4) : la colonne de droite reste vide, ni marche ni texte.
TEST_F(PodiumLayoutTest, TwoRowsLeaveTheRightColumnEmpty)
{
    const std::vector<PodiumColumn> columns = layout.Compute({{1, "Camille", 195}, {2, "Louis", 120}});

    ASSERT_EQ(columns.size(), 2u);
    EXPECT_EQ(columns[0].name, "Louis");
    EXPECT_EQ(columns[0].x, 12);
    EXPECT_EQ(columns[1].name, "Camille");
    EXPECT_EQ(columns[1].x, 274);
}

// Le nom (CA-3) : entier s'il tient dans les 230 px utiles de la colonne (250 px moins la marge de 10 px de chaque côté), sinon tronqué par « … »
// selon les largeurs réelles. « W » avance de 22 px et « e » de 13 px : « W » + 16 « e » mesure exactement 230 px.
class PodiumNameTest : public PodiumLayoutTest
{
protected:
    std::string NameShownFor(const std::string &name)
    {
        return layout.Compute({{1, name, 0}})[0].name;
    }
};

TEST_F(PodiumNameTest, ANameThatFitsIsShownWhole)
{
    EXPECT_EQ(NameShownFor("Camille"), "Camille"); // 81 px
    EXPECT_EQ(NameShownFor("WWWWWWWWWW"), "WWWWWWWWWW"); // 10 W : 220 px
}

TEST_F(PodiumNameTest, ANameExactlyAsWideAsTheUsableWidthIsShownWhole)
{
    const std::string exact = "W" + std::string(16, 'e');
    ASSERT_EQ(measurer.Width(exact, 0), 230);

    EXPECT_EQ(NameShownFor(exact), exact);
}

TEST_F(PodiumNameTest, ANameOnePixelWiderThanTheUsableWidthIsTruncated)
{
    const std::string tooWide = "W" + std::string(17, 'e'); // 243 px

    EXPECT_EQ(NameShownFor(tooWide), "W" + std::string(14, 'e') + "…"); // 22 + 14 × 13 + 17 = 221 px ; une lettre de plus : 234 px
}

TEST_F(PodiumNameTest, ATooWideNameOfTwelveWideLettersKeepsTheLongestBeginningThatFitsWithTheEllipsis)
{
    EXPECT_EQ(NameShownFor("WWWWWWWWWWWW"), "WWWWWWWWW…"); // 9 W + « … » : 215 px ; 10 W + « … » : 237 px
}

TEST_F(PodiumNameTest, ANameOfFiftyFiveCharactersIsTruncatedAndStaysWithinTheUsableWidth)
{
    const std::string shown = NameShownFor("Jean-Baptiste Alexandre Dupont-Martin de la Fontaine-Lef");

    ASSERT_EQ(shown.substr(shown.size() - std::string("…").size()), "…");
    EXPECT_LE(measurer.Width(shown, 0), 230);
}

// Un caractère UTF-8 n'est jamais coupé en deux (même règle que le bandeau du haut) : « É » avance de 12 px, 17 É et « … » mesurent 221 px, 18 É et « … » 233 px.
TEST_F(PodiumNameTest, AnAccentedCharacterIsNeverCutInTwo)
{
    std::string name;
    for (int i = 0; i < 25; ++i)
        name += "É";

    std::string expected;
    for (int i = 0; i < 17; ++i)
        expected += "É";
    EXPECT_EQ(NameShownFor(name), expected + "…");
}

// Les deux côtés de la borne de 230 px : 230 px tient (test plus haut), 231 px (4 « W » et 11 « e ») est tronqué.
TEST_F(PodiumNameTest, ANameOfTwoHundredAndThirtyOnePixelsIsTruncated)
{
    const std::string name = "WWWW" + std::string(11, 'e');
    ASSERT_EQ(measurer.Width(name, 0), 231);

    const std::string shown = NameShownFor(name);

    EXPECT_EQ(shown, "WWWW" + std::string(9, 'e') + "…"); // 88 + 117 + 17 = 222 px ; une lettre de plus : 235 px
}

// Le score (CA-3) : « N pts », sans singulier (« 1 pts »), « 0 pts » pour zéro ; le rang écrit est un entier lu tel quel.
TEST_F(PodiumLayoutTest, TheScoreIsWrittenAsPointsEvenForZero)
{
    EXPECT_EQ(layout.Compute({{1, "Camille", 0}})[0].score, "0 pts");
    EXPECT_EQ(layout.Compute({{1, "Camille", 1200}})[0].score, "1200 pts"); // 97 px
    EXPECT_EQ(layout.Compute({{1, "Camille", 195}})[0].score, "195 pts");
}

// Aucune ligne, aucune colonne (le presenter ne produit pas de podium vide).
TEST_F(PodiumLayoutTest, NoRowsGiveNoColumns)
{
    EXPECT_TRUE(layout.Compute({}).empty());
}

// Au-delà de trois lignes, les suivantes ne sont pas posées (CA-2).
TEST_F(PodiumLayoutTest, OnlyTheFirstThreeRowsAreLaidOut)
{
    const std::vector<PodiumColumn> columns = layout.Compute({{1, "A", 4}, {2, "B", 3}, {3, "C", 2}, {4, "D", 1}});

    ASSERT_EQ(columns.size(), 3u);
    EXPECT_EQ(columns[0].name, "B");
    EXPECT_EQ(columns[1].name, "A");
    EXPECT_EQ(columns[2].name, "C");
}

// Hauteurs (CA-2, CA-3, géométrie de la spec) : les marches posent leur pied sur la ligne y 380 ; au-dessus de chacune, le score (44 px), le nom (44 px)
// et, pour la première, la couronne (28 px). La première colonne mesure 244 px dans la bande de 256 px (y 124 à 380) : rien ne déborde vers le haut.
TEST_F(PodiumLayoutTest, EachColumnStacksTheStepTheScoreTheNameAndTheCrownFromTheLineOfTheStepsUp)
{
    const std::vector<PodiumColumn> columns = layout.Compute({{1, "Camille", 195}, {2, "Louis", 120}, {3, "Inès", 20}});

    EXPECT_EQ(columns[0].stepTop, 292); // 380 − 88
    EXPECT_EQ(columns[0].scoreTop, 248);
    EXPECT_EQ(columns[0].nameTop, 204);
    EXPECT_EQ(columns[1].stepTop, 252); // 380 − 128
    EXPECT_EQ(columns[1].scoreTop, 208);
    EXPECT_EQ(columns[1].nameTop, 164);
    EXPECT_EQ(columns[1].crownTop, 136);
    EXPECT_EQ(columns[2].stepTop, 320); // 380 − 60
    EXPECT_EQ(columns[2].scoreTop, 276);
    EXPECT_EQ(columns[2].nameTop, 232);
}

TEST_F(PodiumLayoutTest, TheTallestColumnStaysInsideTheBandOfThePodium)
{
    const std::vector<PodiumColumn> columns = layout.Compute({{1, "Camille", 195}});

    EXPECT_GE(columns[0].crownTop, PodiumLayout::BandTop);
}

// La bande du podium (US-FW-018, géométrie, et CA-9) commence à y 124 : sous le bandeau du haut (y 0 à 60) et l'en-tête de 60 px (y 60 à 120),
// avec 4 px d'écart entre le bas de l'en-tête et le haut de la bande : déduit (124 − 120) des ordonnées que la spec écrit, pas écrit lui-même.
TEST(PodiumBandGeometryTest, TheBandStartsAtY124FourPixelsBelowTheHeaderThatEndsAtY120)
{
    EXPECT_EQ(120, HeaderBand::Bottom);
    EXPECT_EQ(124, PodiumLayout::BandTop);
    EXPECT_EQ(4, PodiumLayout::HeaderGap);
}

// La ligne du buzzer reconnu hors des trois marches (US-FW-018 CA-2) : dans la bande du bas, de y 380 à y 480, centrée (12 px de chaque côté), la même ligne que le classement intermédiaire (cercle neutre, rang en blanc).
TEST_F(PodiumLayoutTest, TheRowOfTheBuzzerBelowThePodiumIsCentredInTheBottomBand)
{
    const std::optional<RankingRowBox> box = layout.BuzzerRow(RankingRow{3, "Louis", 0});

    ASSERT_TRUE(box.has_value());
    EXPECT_EQ(392, box->top);
    EXPECT_EQ(box->top - PodiumLayout::BandBottom, 480 - (box->top + box->height)); // autant d'espace au-dessus qu'au-dessous
    EXPECT_EQ("3", box->rank);
    EXPECT_EQ("Louis", box->name);
    EXPECT_EQ("0 pts", box->score);
    EXPECT_EQ(Palette::NeutralCircle, box->circleColor);
    EXPECT_EQ(Palette::White, box->rankColor);
}

TEST_F(PodiumLayoutTest, NoRowForTheBuzzerLeavesTheBottomBandEmpty)
{
    EXPECT_FALSE(layout.BuzzerRow(std::nullopt).has_value());
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
