#include <gtest/gtest.h>
#include <algorithm>
#include <iterator>
#include <string>
#include <vector>
#include "DisplayState.h"
#include "FontMetrics.h"
#include "GfxFontMetrics.h"
#include "GfxFonts.h"
#include "HubMessage.h"
#include "ProportionalTextMeasurer.h"
#include "ScreenModel.h"
#include "ColoredText.h"
#include "Palette.h"
#include "StatusBannerText.h"
#include "TextArea.h"
#include "TextLayout.h"
#include "TopBar.h"
#include "TopBarName.h"
#include "BoardPanel.h"
#include "../mocks/RealFonts.h"

using Lines = std::vector<std::string>;

// Dalle 800x480 de la CrowPanel avec une marge de 10 px, police de base 6x8 (LovyanGFX).
// Tailles 0, 1, 2 = échelles 5, 4, 3 : 26 colonnes x 11 lignes ; 32 x 14 ; 43 x 19.
static const int AreaWidth = 780;
static const int AreaHeight = 460;
static const int CellWidth = 6;
static const int CellHeight = 8;

// Une seule taille, un pixel par caractère : la largeur de la zone se lit en colonnes.
class OnePixelPerCharacter : public TextMeasurer
{
public:
    int SizeCount() const override
    {
        return 1;
    }

    int Width(const std::string &text, int) const override
    {
        return static_cast<int>(Utf8::CharacterCount(text));
    }

    int LineHeight(int) const override
    {
        return 1;
    }
};

static Lines WrapAtColumns(const std::string &text, int columns)
{
    OnePixelPerCharacter measurer;
    TextLayout layout(measurer, columns, 1000);
    return layout.Wrap(text, 0);
}

static std::string Repeat(const std::string &unit, int times)
{
    std::string text;
    for (int i = 0; i < times; ++i)
        text += unit;
    return text;
}

TEST(TextLayoutWrapTest, EmptyTextShouldHaveNoLine)
{
    EXPECT_EQ(WrapAtColumns("", 10), Lines{});
}

TEST(TextLayoutWrapTest, TextThatFitsShouldStayOnOneLine)
{
    EXPECT_EQ(WrapAtColumns("Partie en cours", 26), Lines{"Partie en cours"});
}

TEST(TextLayoutWrapTest, TextShouldBreakAtTheLastSpaceThatFits)
{
    EXPECT_EQ(WrapAtColumns("Question QCM en cours", 10), (Lines{"Question", "QCM en", "cours"}));
}

TEST(TextLayoutWrapTest, WordsFillingTheLineExactlyShouldStayTogether)
{
    EXPECT_EQ(WrapAtColumns("ab cd", 5), Lines{"ab cd"});
}

TEST(TextLayoutWrapTest, SpaceBetweenWordsShouldCountAsAColumn)
{
    EXPECT_EQ(WrapAtColumns("ab cd", 4), (Lines{"ab", "cd"}));
}

TEST(TextLayoutWrapTest, EverySpaceOfALineShouldCountAsAColumn)
{
    EXPECT_EQ(WrapAtColumns("a b c d", 5), (Lines{"a b c", "d"}));
}

TEST(TextLayoutWrapTest, WordFillingTheWholeLineShouldLeaveTheNextWordForTheNextLine)
{
    EXPECT_EQ(WrapAtColumns("abcd efgh", 4), (Lines{"abcd", "efgh"}));
}

TEST(TextLayoutWrapTest, WordLongerThanTheLineShouldBeSplit)
{
    EXPECT_EQ(WrapAtColumns("abcdefghij", 4), (Lines{"abcd", "efgh", "ij"}));
}

TEST(TextLayoutWrapTest, RestOfASplitWordShouldShareItsLineWithTheNextWord)
{
    EXPECT_EQ(WrapAtColumns("abcdefghij k", 4), (Lines{"abcd", "efgh", "ij k"}));
}

TEST(TextLayoutWrapTest, WordLongerThanTheLineShouldStartOnANewLine)
{
    EXPECT_EQ(WrapAtColumns("ab cdefghij", 4), (Lines{"ab", "cdef", "ghij"}));
}

TEST(TextLayoutWrapTest, ExtraSpacesShouldBeIgnored)
{
    EXPECT_EQ(WrapAtColumns("  ab   cd  ", 10), Lines{"ab cd"});
}

TEST(TextLayoutWrapTest, AccentedCharacterShouldCountAsOneColumn)
{
    EXPECT_EQ(WrapAtColumns("éé éé", 5), Lines{"éé éé"});
}

TEST(TextLayoutWrapTest, SplitShouldNotCutInsideAnAccentedCharacter)
{
    EXPECT_EQ(WrapAtColumns("ééé", 2), (Lines{"éé", "é"}));
}

TEST(TextLayoutWrapTest, QuestionMarkShouldFollowTheWordBeforeItToTheNextLine)
{
    // "aaa bbb" remplit les 7 colonnes : le « ? » ne tient pas, « bbb » l'accompagne sur la ligne suivante
    EXPECT_EQ(WrapAtColumns("aaa bbb ?", 7), (Lines{"aaa", "bbb ?"}));
}

TEST(TextLayoutWrapTest, ExclamationColonSemicolonClosingQuoteAndParenthesisShouldFollowTheWordBeforeThemToo)
{
    for (const std::string sign : {"!", ":", ";", "»", ")"})
    {
        SCOPED_TRACE(sign);
        EXPECT_EQ(WrapAtColumns("aaa bbb " + sign, 7), (Lines{"aaa", "bbb " + sign}));
    }
}

TEST(TextLayoutWrapTest, PercentEuroAndEllipsisShouldFollowTheWordBeforeThemToTheNextLine)
{
    // « 50 » remplit la ligne avec « aaa » : le signe ne tient pas, « 50 » l'accompagne sur la ligne suivante
    for (const std::string sign : {"%", "€", "…"})
    {
        SCOPED_TRACE(sign);
        EXPECT_EQ(WrapAtColumns("aaa 50 " + sign, 6), (Lines{"aaa", "50 " + sign}));
    }
}

TEST(TextLayoutWrapTest, WordMadeOnlyOfSignsShouldFollowTheWordBeforeItLikeASingleSign)
{
    EXPECT_EQ(WrapAtColumns("aaa bbb ?!", 7), (Lines{"aaa", "bbb ?!"}));
    EXPECT_EQ(WrapAtColumns("aaa bbb »?", 7), (Lines{"aaa", "bbb »?"}));
}

TEST(TextLayoutWrapTest, SignsInARowShouldAllFollowTheWordBeforeThem)
{
    // « bbb » » tient en fin de ligne, le « ? » non : « bbb » doit le suivre avec son « » »
    EXPECT_EQ(WrapAtColumns("aaa bbb » ?", 9), (Lines{"aaa", "bbb » ?"}));
}

TEST(TextLayoutWrapTest, SignThatFitsShouldStayOnTheLineOfTheWordBeforeIt)
{
    EXPECT_EQ(WrapAtColumns("aaa bbb ?", 9), (Lines{"aaa bbb ?"}));
}

TEST(TextLayoutWrapTest, TextAfterAMovedSignShouldContinueOnTheSameLineOrTheNext)
{
    EXPECT_EQ(WrapAtColumns("aaa bbb ? ccc", 7), (Lines{"aaa", "bbb ?", "ccc"}));
    EXPECT_EQ(WrapAtColumns("aaa bbb ? cc", 8), (Lines{"aaa", "bbb ? cc"}));
}

TEST(TextLayoutWrapTest, SignShouldStayAloneWhenItsWordIsAloneOnItsLine)
{
    EXPECT_EQ(WrapAtColumns("aaaa ?", 4), (Lines{"aaaa", "?"}));
}

TEST(TextLayoutWrapTest, SignShouldStayAloneWhenTheWordAndTheSignsAlreadyMovedBeforeItFillTheLine)
{
    // « ? » déplace « bbb » ; « ?! » ne tient plus avec « bbb ? » (8 colonnes) : il part seul, « bbb ? » ne bouge plus
    EXPECT_EQ(WrapAtColumns("aaa bbb ? ?!", 7), (Lines{"aaa", "bbb ?", "?!"}));
}

TEST(TextLayoutWrapTest, SignShouldFollowTheRestOfASplitWord)
{
    EXPECT_EQ(WrapAtColumns("aaaaaaaaa ?", 7), (Lines{"aaaaaaa", "aa ?"}));
}

TEST(TextLayoutWrapTest, OpeningGuillemetShouldGoToTheNextLineWithTheWordItOpens)
{
    // « aaa bbb « » remplit les 9 colonnes, mais « « ccc » ne tient pas à sa suite : le « « » part avec « ccc »
    EXPECT_EQ(WrapAtColumns("aaa bbb « ccc", 9), (Lines{"aaa bbb", "« ccc"}));
}

TEST(TextLayoutWrapTest, OpeningGuillemetThatFitsWithItsWordShouldStayOnTheLine)
{
    EXPECT_EQ(WrapAtColumns("aaa « ccc", 9), (Lines{"aaa « ccc"}));
}

TEST(TextLayoutWrapTest, OpeningGuillemetShouldStayAloneWhenItAndItsWordWouldNotFitTogetherOnALine)
{
    // « « aaaa » fait 6 colonnes pour 4 : le « « » n'emmène rien et garde la place d'un mot ordinaire
    EXPECT_EQ(WrapAtColumns("« aaaa", 4), (Lines{"«", "aaaa"}));
}

TEST(TextLayoutWrapTest, OpeningGuillemetAtTheEndOfTheTextShouldStayWhereItIs)
{
    EXPECT_EQ(WrapAtColumns("aaa bbb «", 7), (Lines{"aaa bbb", "«"}));
}

TEST(TextLayoutWrapTest, SpacesBetweenTheOpeningGuillemetAndItsWordShouldBeIgnored)
{
    EXPECT_EQ(WrapAtColumns("aaa bbb «   ccc", 9), (Lines{"aaa bbb", "« ccc"}));
}

TEST(TextLayoutWrapTest, ClosingSignShouldTakeTheWholeQuotationToTheNextLine)
{
    // « aaa « bbb » » fait 11 colonnes pour 9 : le « » » ne tient pas, « « bbb » le suit sur la ligne suivante
    EXPECT_EQ(WrapAtColumns("aaa « bbb »", 9), (Lines{"aaa", "« bbb »"}));
}

TEST(TextLayoutWrapTest, LineFeedShouldBreakTheLineEvenWhenTheTextFits)
{
    EXPECT_EQ(WrapAtColumns("ab\ncd", 10), (Lines{"ab", "cd"}));
}

TEST(TextLayoutWrapTest, EachPartBetweenLineFeedsShouldBeWrappedOnItsOwn)
{
    // « ccc » ne rejoint pas la ligne de « aaa bbb », et « ddd » ne rejoint pas celle de « ccc » : chaque partie repart d'une ligne vide
    EXPECT_EQ(WrapAtColumns("aaa bbb\nccc ddd eee", 7), (Lines{"aaa bbb", "ccc ddd", "eee"}));
}

TEST(TextLayoutWrapTest, LineFeedShouldNotChangeHowALongPartIsWrapped)
{
    EXPECT_EQ(WrapAtColumns("aaa bbb ccc\nd", 7), (Lines{"aaa bbb", "ccc", "d"}));
}

TEST(TextLayoutWrapTest, ConsecutiveLineFeedsShouldNotLeaveAnEmptyLine)
{
    EXPECT_EQ(WrapAtColumns("ab\n\ncd", 10), (Lines{"ab", "cd"}));
}

TEST(TextLayoutWrapTest, LineFeedAtTheStartOrAtTheEndOfTheTextShouldAddNoLine)
{
    EXPECT_EQ(WrapAtColumns("\nab\n", 10), (Lines{"ab"}));
}

TEST(TextLayoutWrapTest, TextMadeOnlyOfLineFeedsShouldHaveNoLine)
{
    EXPECT_EQ(WrapAtColumns("\n\n", 10), Lines{});
}

TEST(TextLayoutWrapTest, SignAfterALineFeedShouldNotFollowTheWordBeforeTheLineFeed)
{
    EXPECT_EQ(WrapAtColumns("aaa\n? bbb", 10), (Lines{"aaa", "? bbb"}));
}

TEST(TextLayoutWrapTest, NoColumnShouldBehaveLikeOneColumn)
{
    EXPECT_EQ(WrapAtColumns("ab", 0), (Lines{"a", "b"}));
}

// Police à chasse variable : 'i' et espace font 1 px, tout autre caractère 3 px.
// Deux tailles : la 0 (la plus grande) mesure 2 px de haut par ligne, la 1 en mesure 1 (largeurs inchangées).
class NarrowLettersMeasurer : public TextMeasurer
{
public:
    int SizeCount() const override
    {
        return 2;
    }

    int Width(const std::string &text, int) const override
    {
        int width = 0;
        for (size_t i = 0; i < text.size(); ++i)
            width += (text[i] == 'i' || text[i] == ' ') ? 1 : 3;
        return width;
    }

    int LineHeight(int size) const override
    {
        return 2 - size;
    }
};

TEST(TextLayoutProportionalTest, NarrowLettersShouldLetMoreCharactersFitOnALine)
{
    NarrowLettersMeasurer measurer;
    TextLayout layout(measurer, 6, 1000);
    EXPECT_EQ(layout.Wrap("iiiiii mm", 0), (Lines{"iiiiii", "mm"}));
}

TEST(TextLayoutProportionalTest, WideLettersShouldBreakBeforeTheyWouldInColumns)
{
    NarrowLettersMeasurer measurer;
    TextLayout layout(measurer, 6, 1000);
    EXPECT_EQ(layout.Wrap("mmm", 0), (Lines{"mm", "m"}));
}

TEST(TextLayoutProportionalTest, SpaceShouldBeMeasuredLikeAnyOtherCharacter)
{
    NarrowLettersMeasurer measurer;
    TextLayout layout(measurer, 7, 1000);
    EXPECT_EQ(layout.Wrap("i mm", 0), (Lines{"i", "mm"}));
}

TEST(TextLayoutProportionalTest, SignShouldStayAloneWhenItsWordAndItWouldNotFitTogetherOnTheNextLine)
{
    NarrowLettersMeasurer measurer;
    TextLayout layout(measurer, 8, 1000);
    // "i mm" (8 px) remplit la ligne ; « mm ? » ferait 10 px : déplacer « mm » ne ferait que déborder
    EXPECT_EQ(layout.Wrap("i mm ?", 0), (Lines{"i mm", "?"}));
}

TEST(TextLayoutProportionalTest, ComputeShouldJudgeTheHeightWithTheLineHeightOfEachSize)
{
    NarrowLettersMeasurer measurer;
    TextLayout layout(measurer, 6, 3);
    // "mm mm" fait 2 lignes : 2 x 2 = 4 px en taille 0 (trop haut), 2 x 1 = 2 px en taille 1 (tient)
    TextLines result = layout.Compute("mm mm");
    EXPECT_EQ(result.size, 1);
    EXPECT_EQ(result.lines, (Lines{"mm", "mm"}));
}

TEST(TextLayoutProportionalTest, ComputeShouldCountTheLinesMadeByLineFeeds)
{
    NarrowLettersMeasurer measurer;
    TextLayout layout(measurer, 6, 3);
    // « mm » et « mm » tiendraient sur une ligne sans le saut de ligne : 2 lignes x 2 px = 4 px en taille 0 (trop haut)
    TextLines result = layout.Compute("mm\nmm");
    EXPECT_EQ(result.size, 1);
    EXPECT_EQ(result.lines, (Lines{"mm", "mm"}));
}

TEST(TextLayoutProportionalTest, TextFillingTheHeightExactlyShouldKeepTheSize)
{
    NarrowLettersMeasurer measurer;
    TextLayout layout(measurer, 6, 4);
    // 2 lignes x 2 px = 4 px = la hauteur de la zone
    TextLines result = layout.Compute("mm mm");
    EXPECT_EQ(result.size, 0);
}

// Trois tailles d'une cellule fixe agrandie par un facteur entier : la taille 0 est à l'échelle 5, la dernière à l'échelle 3.
class ScaledCellMeasurer : public TextMeasurer
{
public:
    int SizeCount() const override
    {
        return 3;
    }

    int Width(const std::string &text, int size) const override
    {
        return static_cast<int>(Utf8::CharacterCount(text)) * CellWidth * ScaleOf(size);
    }

    int LineHeight(int size) const override
    {
        return CellHeight * ScaleOf(size);
    }

    int ScaleOf(int size) const
    {
        return 5 - size;
    }
};

class TextLayoutComputeTest : public ::testing::Test
{
protected:
    ScaledCellMeasurer measurer;
    TextLayout layout{measurer, AreaWidth, AreaHeight};
};

TEST_F(TextLayoutComputeTest, ShortTextShouldUseTheLargestSize)
{
    TextLines result = layout.Compute("Connecté");
    EXPECT_EQ(measurer.ScaleOf(result.size), 5);
    EXPECT_EQ(result.lines, Lines{"Connecté"});
}

TEST_F(TextLayoutComputeTest, TextFillingTheRowsOfTheLargestScaleShouldKeepIt)
{
    TextLines result = layout.Compute(Repeat("x", 26 * 11));
    EXPECT_EQ(measurer.ScaleOf(result.size), 5);
    EXPECT_EQ(result.lines.size(), 11u);
}

TEST_F(TextLayoutComputeTest, TextBeyondTheRowsOfTheLargestScaleShouldUseTheNextScale)
{
    TextLines result = layout.Compute(Repeat("x", 26 * 11 + 1));
    EXPECT_EQ(measurer.ScaleOf(result.size), 4);
    EXPECT_EQ(result.lines.size(), 9u);
}

TEST_F(TextLayoutComputeTest, TextFillingTheRowsOfTheNextScaleShouldKeepIt)
{
    TextLines result = layout.Compute(Repeat("x", 32 * 14));
    EXPECT_EQ(measurer.ScaleOf(result.size), 4);
    EXPECT_EQ(result.lines.size(), 14u);
}

TEST_F(TextLayoutComputeTest, TextBeyondTheRowsOfTheNextScaleShouldUseTheSmallestScale)
{
    TextLines result = layout.Compute(Repeat("x", 32 * 14 + 1));
    EXPECT_EQ(measurer.ScaleOf(result.size), 3);
    EXPECT_EQ(result.lines.size(), 11u);
}

TEST_F(TextLayoutComputeTest, WordTooWideForALargeSizeShouldStayWholeOnASmallerOne)
{
    // 30 caractères : 900 px en échelle 5 (trop large), 720 px en échelle 4 (tient)
    EXPECT_EQ(layout.Wrap(Repeat("x", 30), 1), Lines{Repeat("x", 30)});
}

TEST_F(TextLayoutComputeTest, WordTooWideForALargeSizeShouldShareItsLineOnASmallerOne)
{
    // "a " + 28 x : 840 px pour le mot seul en échelle 5 (trop large), 720 px la ligne entière en échelle 4
    EXPECT_EQ(layout.Wrap("a " + Repeat("x", 28), 1), Lines{"a " + Repeat("x", 28)});
}

// US-FW-008 CA-2 : la taille retenue est la plus grande où le texte tient en hauteur sans qu'aucun mot soit coupé. Un mot de 26 caractères fait 780 px en échelle 5, la largeur de la zone :
// il y reste entier ; un de 27 (810 px) serait coupé, il passe en échelle 4 (648 px). Les deux côtés de la borne.
TEST_F(TextLayoutComputeTest, WordExactlyAsWideAsALineAtTheLargestSizeShouldKeepIt)
{
    TextLines result = layout.Compute(Repeat("x", 26));
    EXPECT_EQ(measurer.ScaleOf(result.size), 5);
    EXPECT_EQ(result.lines, Lines{Repeat("x", 26)});
}

TEST_F(TextLayoutComputeTest, WordOneCharacterWiderThanALineAtTheLargestSizeShouldTakeTheNextSizeWhole)
{
    TextLines result = layout.Compute(Repeat("x", 27));
    EXPECT_EQ(measurer.ScaleOf(result.size), 4);
    EXPECT_EQ(result.lines, Lines{Repeat("x", 27)});
}

// Chaque mot est jugé, pas seulement le premier : « a » tient, le mot de 27 caractères qui le suit (810 px en échelle 5) serait coupé, le texte passe en échelle 4, sur une ligne (696 px).
TEST_F(TextLayoutComputeTest, WordTooWideAfterAShortOneShouldAlsoTakeTheNextSizeWhole)
{
    TextLines result = layout.Compute("a " + Repeat("x", 27));
    EXPECT_EQ(measurer.ScaleOf(result.size), 4);
    EXPECT_EQ(result.lines, Lines{"a " + Repeat("x", 27)});
}

// 35 caractères : 1 050 px en échelle 5, 840 px en échelle 4 (coupé aux deux), 630 px en échelle 3 : la plus petite taille est la seule qui garde le mot entier.
TEST_F(TextLayoutComputeTest, WordCutAtTheTwoLargerSizesShouldTakeTheSmallestWhole)
{
    TextLines result = layout.Compute(Repeat("x", 35));
    EXPECT_EQ(measurer.ScaleOf(result.size), 3);
    EXPECT_EQ(result.lines, Lines{Repeat("x", 35)});
}

// 50 caractères (900 px en échelle 3) : aucune taille ne garde le mot entier. Comportement d'avant inchangé (US-FW-008 CA-3) : la plus grande taille qui tient en hauteur, mot coupé à la lettre.
TEST_F(TextLayoutComputeTest, WordTooWideForEverySizeShouldKeepTheLargestSizeThatFitsInTheHeight)
{
    TextLines result = layout.Compute(Repeat("x", 50));
    EXPECT_EQ(measurer.ScaleOf(result.size), 5);
    EXPECT_EQ(result.lines, (Lines{Repeat("x", 26), Repeat("x", 24)}));
}

// `LinePreference::FewestLines` (carte de proposition) : deux mots de 14 caractères (29 avec l'espace) font deux lignes en échelle 5 (26 colonnes) et une seule en échelle 4 (32 colonnes). Par défaut, la plus grande taille gagne encore.
TEST_F(TextLayoutComputeTest, FewestLinesShouldTakeASmallerSizeThatSavesALine)
{
    const std::string text = Repeat("x", 14) + " " + Repeat("x", 14);

    TextLines fewest = layout.Compute(text, LinePreference::FewestLines);
    TextLines largest = layout.Compute(text);

    EXPECT_EQ(measurer.ScaleOf(fewest.size), 4);
    EXPECT_EQ(fewest.lines, Lines{text});
    EXPECT_EQ(measurer.ScaleOf(largest.size), 5);
    EXPECT_EQ(largest.lines.size(), 2u);
}

// Trois mots de 14 caractères (44 avec les espaces) : trois lignes en échelle 5, deux en échelle 4 (32 colonnes) et deux en échelle 3 (43 colonnes). À nombre de lignes égal, la plus grande taille gagne : l'échelle 4.
TEST_F(TextLayoutComputeTest, FewestLinesShouldKeepTheLargestSizeAmongTheSizesWithTheFewestLines)
{
    const std::string word = Repeat("x", 14);
    TextLines result = layout.Compute(word + " " + word + " " + word, LinePreference::FewestLines);

    EXPECT_EQ(measurer.ScaleOf(result.size), 4);
    EXPECT_EQ(result.lines.size(), 2u);
}

// Quand aucune taille ne garde le mot entier (50 caractères, 43 colonnes au plus), les deux préférences donnent la même chose (CA-3).
TEST_F(TextLayoutComputeTest, FewestLinesShouldFallBackLikeTheLargestSizeWhenNoSizeKeepsTheWordWhole)
{
    TextLines result = layout.Compute(Repeat("x", 50), LinePreference::FewestLines);

    EXPECT_EQ(measurer.ScaleOf(result.size), 5);
    EXPECT_EQ(result.lines, (Lines{Repeat("x", 26), Repeat("x", 24)}));
}

// Un saut de ligne sépare deux mots comme une espace : deux mots de 20 caractères (600 px chacun en échelle 5) restent entiers en échelle 5, même si, collés, ils feraient 41 caractères.
TEST_F(TextLayoutComputeTest, LineFeedShouldSeparateTheWordsJudgedWhole)
{
    TextLines result = layout.Compute(Repeat("x", 20) + "\n" + Repeat("x", 20));
    EXPECT_EQ(measurer.ScaleOf(result.size), 5);
    EXPECT_EQ(result.lines, (Lines{Repeat("x", 20), Repeat("x", 20)}));
}

// Un texte qui ne tient pas dans la zone à la plus petite taille est coupé : on garde les lignes qui tiennent en hauteur,
// et la dernière finit par « … » sans dépasser la largeur (US-FW-008 CA-7).
TEST_F(TextLayoutComputeTest, TextBeyondTheSmallestScaleShouldKeepTheLinesThatFitAndEndWithAnEllipsis)
{
    TextLines result = layout.Compute(Repeat("x", 43 * 19 + 1));
    EXPECT_EQ(measurer.ScaleOf(result.size), 3);
    ASSERT_EQ(result.lines.size(), 19u);
    EXPECT_EQ(result.lines.back(), Repeat("x", 42) + "…");
    EXPECT_LE(measurer.Width(result.lines.back(), result.size), AreaWidth);
}

// Le résultat dit si le texte a été coupé : les mises en page qui réservent de la place (pastille d'une carte) le savent ainsi sans mesurer la hauteur elles-mêmes.
TEST_F(TextLayoutComputeTest, TheResultShouldTellWhetherTheTextWasCut)
{
    EXPECT_TRUE(layout.Compute(Repeat("x", 43 * 19 + 1)).cut);
    EXPECT_FALSE(layout.Compute(Repeat("x", 43 * 19)).cut);
    EXPECT_FALSE(layout.Compute("Connecté").cut);
}

// La limite est incluse : un texte qui remplit exactement les 19 lignes de la plus petite taille n'est pas coupé.
TEST_F(TextLayoutComputeTest, TextFillingTheRowsOfTheSmallestScaleShouldNotBeCut)
{
    TextLines result = layout.Compute(Repeat("x", 43 * 19));
    EXPECT_EQ(measurer.ScaleOf(result.size), 3);
    EXPECT_EQ(result.lines.size(), 19u);
    EXPECT_EQ(result.lines.back(), Repeat("x", 43));
}

// Des lignes séparées par des sauts de ligne (CA-5) sont coupées de même : la dernière ligne gardée porte le « … ».
TEST_F(TextLayoutComputeTest, LinesMadeOfLineFeedsBeyondTheSmallestScaleShouldBeCutWithAnEllipsis)
{
    std::string text;
    for (int line = 0; line < 30; ++line)
        text += (line ? "\n" : "") + std::string("a");
    TextLines result = layout.Compute(text);
    ASSERT_EQ(result.lines.size(), 19u);
    EXPECT_EQ(result.lines.back(), "a…");
}

// Une zone plus basse qu'une ligne de la plus petite taille garde tout de même une ligne.
TEST_F(TextLayoutComputeTest, AOneLineTextInAnAreaLowerThanOneLineShouldBeKeptAsItIsNotCut)
{
    TextLayout flat{measurer, AreaWidth, 10};
    TextLines result = flat.Compute("Oui");
    EXPECT_EQ(result.lines, Lines{"Oui"});
    EXPECT_FALSE(result.cut);
}

TEST_F(TextLayoutComputeTest, AnAreaLowerThanOneLineShouldKeepOneEllipsizedLine)
{
    TextLayout flat{measurer, AreaWidth, 10};
    TextLines result = flat.Compute(Repeat("x", 100));
    ASSERT_EQ(result.lines.size(), 1u);
    EXPECT_EQ(result.lines.front(), Repeat("x", 42) + "…");
}

// Contrat de la fonctionnalité : un titre de question (250 caractères au plus, US-005 CA-4)
// tient sur la dalle quelle que soit la longueur de ses mots.
TEST_F(TextLayoutComputeTest, QuestionTitleOfTheMaximumLengthShouldFitOnTheScreenWhateverItsWords)
{
    std::vector<std::string> titles;
    for (int wordLength = 1; wordLength <= 60; ++wordLength)
        titles.push_back(Repeat(Repeat("x", wordLength) + " ", 250).substr(0, 250));
    for (int wordLength = 1; wordLength <= 60; ++wordLength)
        titles.push_back(Repeat(Repeat("x", wordLength) + " a ", 250).substr(0, 250));
    titles.push_back(Repeat("é", 250));

    for (const std::string &title : titles)
    {
        SCOPED_TRACE(title);
        TextLines result = layout.Compute(title);
        EXPECT_LE(static_cast<int>(result.lines.size()) * measurer.LineHeight(result.size), AreaHeight);
    }
}

// Police proportionnelle factice : 'i' étroit, 'W' large, tous les autres glyphes (espace compris) à `advance`.
static FontMetrics ProportionalFont(int lineHeight, int advance, int narrow, int wide)
{
    std::vector<int> advances(FontMetrics::LastCode - FontMetrics::FirstCode + 1, advance);
    advances['i' - FontMetrics::FirstCode] = narrow;
    advances['W' - FontMetrics::FirstCode] = wide;
    return FontMetrics(lineHeight, advances);
}

TEST(TextLayoutProportionalTest, SameNumberOfCharactersShouldWrapDifferentlyWhenGlyphsAreWider)
{
    ProportionalTextMeasurer measurer({ProportionalFont(10, 20, 10, 50)});
    TextLayout layout(measurer, 130, 1000);
    EXPECT_EQ(layout.Wrap("ii ii", 0), (Lines{"ii ii"}));
    EXPECT_EQ(layout.Wrap("WW WW", 0), (Lines{"WW", "WW"}));
}

TEST(TextLayoutProportionalTest, SizeShouldBeChosenFromGlyphWidthsNotFromTheNumberOfCharacters)
{
    ProportionalTextMeasurer measurer({ProportionalFont(60, 20, 10, 50), ProportionalFont(30, 10, 5, 25)});
    TextLayout layout(measurer, 120, 100);
    const TextLines wide = layout.Compute("WW WW"); // grande taille : 2 lignes de 60 px = 120 > 100
    EXPECT_EQ(wide.size, 1);
    EXPECT_EQ(wide.lines, (Lines{"WW WW"}));
    const TextLines narrow = layout.Compute("ii ii"); // grande taille : 1 ligne de 60 px
    EXPECT_EQ(narrow.size, 0);
    EXPECT_EQ(narrow.lines, (Lines{"ii ii"}));
}

// La plus petite police (Oswald 30 px). Si un titre de 250 caractères tient à cette taille, il tient à toutes : `Compute`
// ne garde une plus grande taille que si le texte y tient aussi.
static ProportionalTextMeasurer SmallestRealFont()
{
    return ProportionalTextMeasurer({RealFonts::Oswald30()});
}

static ProportionalTextMeasurer ThreeRealFonts()
{
    return RealFonts::Three();
}

static int HeightOf(const TextLines &placed, const TextMeasurer &measurer)
{
    return static_cast<int>(placed.lines.size()) * measurer.LineHeight(placed.size);
}

// Texte de référence : un titre français réaliste, de 250 caractères au plus (US-005 CA-4), avec
// majuscules, chiffres, ponctuation, accents et mots longs. Latin-1 seulement : l'apostrophe est droite.
static const char *const RealisticTitle =
    "Quel navigateur portugais, né à Sabrosa en 1480, a conduit la première expédition à faire le tour de "
    "la Terre pour le compte de l'Espagne, avant de mourir aux Philippines en 1521, sans jamais revoir "
    "Lisbonne ni les îles Moluques de ses rêves ?";

TEST(TextLayoutRealFontTest, RealisticFrenchTitleShouldFitOnTheScreenWithTheRealGlyphWidths)
{
    const ProportionalTextMeasurer measurer = SmallestRealFont();
    const TextLayout layout(measurer, AreaWidth, AreaHeight);
    const std::string title = RealisticTitle;

    EXPECT_GE(Utf8::CharacterCount(title), 240u);
    EXPECT_LE(Utf8::CharacterCount(title), 250u);
    const TextLines placed = layout.Compute(title);
    EXPECT_LE(HeightOf(placed, measurer), AreaHeight);
    EXPECT_EQ(placed.lines.size(), 4u); // largeurs réelles : fige l'étalonnage de la mesure
}

// Constaté au smoke test du 2026-11-03 : à 82 %, le descendant d'une ligne (`q`, `g`, `y`) mord sur l'accent
// de la ligne du dessous. Le pas entre deux lignes doit laisser au moins un pixel entre les deux.
TEST(TextLayoutRealFontTest, LineHeightShouldLeaveRoomBetweenADescenderAndTheAccentOfTheNextLine)
{
    const ProportionalTextMeasurer measurer = SmallestRealFont();

    const int clearance = measurer.LineHeight(0) - OswaldRegular30DescenderDepth - OswaldRegular30AccentHeight;

    EXPECT_GE(clearance, 1);
}

// Même exigence qu'à 30 px, figée telle que mesurée (2 px à 38 px, 4 px à 48 px) : le pas entre deux lignes est 50 px à 38 px et
// 64 px à 48 px, le descendant le plus bas fait 7 et 9 px sous la ligne de base, l'accent le plus haut 41 et 51 px au-dessus.
TEST(TextLayoutRealFontTest, LineHeightShouldLeaveRoomBetweenADescenderAndTheAccentOfTheNextLineAt38Pixels)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();

    EXPECT_EQ(measurer.LineHeight(1), 50);
    EXPECT_EQ(measurer.LineHeight(1) - OswaldRegular38DescenderDepth - OswaldRegular38AccentHeight, 2);
}

TEST(TextLayoutRealFontTest, LineHeightShouldLeaveRoomBetweenADescenderAndTheAccentOfTheNextLineAt48Pixels)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();

    EXPECT_EQ(measurer.LineHeight(0), 64);
    EXPECT_EQ(measurer.LineHeight(0) - OswaldRegular48DescenderDepth - OswaldRegular48AccentHeight, 4);
}

// Œ, œ, ’, … et € sont mesurés avec leur largeur réelle (20, 21, 5, 17 et 15 px en Oswald 30 px), pas avec celle d'un `?`.
TEST(TextLayoutRealFontTest, FrenchLigaturesAndTypographicSymbolsShouldBeMeasuredWithTheirRealWidth)
{
    const ProportionalTextMeasurer measurer = SmallestRealFont();

    EXPECT_EQ(measurer.Width("Œ", 0), 20);
    EXPECT_EQ(measurer.Width("œ", 0), 21);
    EXPECT_EQ(measurer.Width("’", 0), 5);
    EXPECT_EQ(measurer.Width("…", 0), 17);
    EXPECT_EQ(measurer.Width("€", 0), 15);
}

// – (U+2013), — (U+2014), “ (U+201C) et ” (U+201D) ont leur propre largeur (17, 31, 11 et 10 px en Oswald 30 px) : pas celle
// d'un `?` (14 px), que la police leur donnait tant qu'elle n'avait pas leur glyphe.
TEST(TextLayoutRealFontTest, DashesAndCurlyQuotationMarksShouldBeMeasuredWithTheirRealWidth)
{
    const ProportionalTextMeasurer measurer = SmallestRealFont();

    EXPECT_EQ(measurer.Width("–", 0), 17);
    EXPECT_EQ(measurer.Width("—", 0), 31);
    EXPECT_EQ(measurer.Width("“", 0), 11);
    EXPECT_EQ(measurer.Width("”", 0), 10);
}

// Les neuf glyphes hors Latin-1 des deux tests ci-dessus, dans les deux grandes polices, où un `?` fait 18 px (Oswald 38 px) et 23 px (Oswald 48 px).
TEST(TextLayoutRealFontTest, GlyphsBeyondLatin1ShouldBeMeasuredWithTheirRealWidthAt38Pixels)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();

    EXPECT_EQ(measurer.Width("Œ", 1), 26);
    EXPECT_EQ(measurer.Width("œ", 1), 26);
    EXPECT_EQ(measurer.Width("’", 1), 7);
    EXPECT_EQ(measurer.Width("…", 1), 21);
    EXPECT_EQ(measurer.Width("€", 1), 19);
    EXPECT_EQ(measurer.Width("–", 1), 21);
    EXPECT_EQ(measurer.Width("—", 1), 39);
    EXPECT_EQ(measurer.Width("“", 1), 13);
    EXPECT_EQ(measurer.Width("”", 1), 12);
}

TEST(TextLayoutRealFontTest, GlyphsBeyondLatin1ShouldBeMeasuredWithTheirRealWidthAt48Pixels)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();

    EXPECT_EQ(measurer.Width("Œ", 0), 33);
    EXPECT_EQ(measurer.Width("œ", 0), 33);
    EXPECT_EQ(measurer.Width("’", 0), 9);
    EXPECT_EQ(measurer.Width("…", 0), 27);
    EXPECT_EQ(measurer.Width("€", 0), 24);
    EXPECT_EQ(measurer.Width("–", 0), 27);
    EXPECT_EQ(measurer.Width("—", 0), 49);
    EXPECT_EQ(measurer.Width("“", 0), 17);
    EXPECT_EQ(measurer.Width("”", 0), 16);
}

// Même titre tout en majuscules (les majuscules sont les glyphes les plus larges d'un texte réel).
static const char *const RealisticUppercaseTitle =
    "QUEL NAVIGATEUR PORTUGAIS, NÉ À SABROSA EN 1480, A CONDUIT LA PREMIÈRE EXPÉDITION À FAIRE LE TOUR DE "
    "LA TERRE POUR LE COMPTE DE L'ESPAGNE, AVANT DE MOURIR AUX PHILIPPINES EN 1521, SANS JAMAIS REVOIR "
    "LISBONNE NI LES ÎLES MOLUQUES DE SES RÊVES ?";

TEST(TextLayoutRealFontTest, RealisticUppercaseTitleShouldFitOnTheScreenWithTheRealGlyphWidths)
{
    const ProportionalTextMeasurer measurer = SmallestRealFont();
    const TextLayout layout(measurer, AreaWidth, AreaHeight);
    const std::string title = RealisticUppercaseTitle;

    EXPECT_GE(Utf8::CharacterCount(title), 240u);
    EXPECT_LE(Utf8::CharacterCount(title), 250u);
    const TextLines placed = layout.Compute(title);
    EXPECT_LE(HeightOf(placed, measurer), AreaHeight);
    EXPECT_EQ(placed.lines.size(), 4u);
}

// Cas vu à l'écran au smoke test du 2026-11-05 : sur une ligne remplie par « … a une pieuvre », le « ? » restait seul
// sur la ligne suivante. La zone fait ici exactement la largeur de cette ligne, avec les largeurs réelles des glyphes (« œ » compris).
TEST(TextLayoutRealFontTest, QuestionMarkShouldNotBeLeftAloneAtTheEndOfTheQuestionTitle)
{
    const ProportionalTextMeasurer measurer = SmallestRealFont();
    const std::string full = "Question 5 : Combien de cœurs a une pieuvre";
    const TextLayout layout(measurer, measurer.Width(full, 0), AreaHeight);

    EXPECT_EQ(layout.Wrap(full + " ?", 0), (Lines{"Question 5 : Combien de cœurs a une", "pieuvre ?"}));
}

// Même modèle que ci-dessus pour le guillemet ouvrant : la zone fait exactement la largeur de « Question 5 : Qui a écrit « »,
// qui laissait le « « » en fin de ligne et « Germinal » au début de la suivante.
TEST(TextLayoutRealFontTest, OpeningGuillemetShouldNotBeLeftAtTheEndOfALineAwayFromItsWord)
{
    const ProportionalTextMeasurer measurer = SmallestRealFont();
    const std::string full = "Question 5 : Qui a écrit «";
    const TextLayout layout(measurer, measurer.Width(full, 0), AreaHeight);

    EXPECT_EQ(layout.Wrap(full + " Germinal » ?", 0), (Lines{"Question 5 : Qui a écrit", "« Germinal » ?"}));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

TEST(TextLayoutRealFontTest, CharacterWithoutAGlyphShouldBePlacedAsAQuestionMarkOf14Pixels)
{
    const ProportionalTextMeasurer measurer = SmallestRealFont();
    const TextLayout layout(measurer, AreaWidth, AreaHeight);

    const TextLines placed = layout.Compute("\U0001F600");

    ASSERT_EQ(placed.lines, Lines{"?"});
    EXPECT_EQ(measurer.Width(placed.lines[0], 0), 14);
}

TEST(TextLayoutRealFontTest, ControlCodeOtherThanTheLineFeedShouldNotMakeALine)
{
    const ProportionalTextMeasurer measurer = SmallestRealFont();
    const TextLayout layout(measurer, AreaWidth, AreaHeight);

    EXPECT_EQ(layout.Compute("Oui\r\n\tNon").lines, (Lines{"Oui", "Non"}));
    EXPECT_EQ(layout.Compute("\r\t").lines, Lines{});
}

TEST(TextLayoutRealFontTest, EmojiInATextShouldTakeTheRoomOfItsQuestionMarksWhenWrapping)
{
    const ProportionalTextMeasurer measurer = SmallestRealFont();
    const TextLayout layout(measurer, measurer.Width("Brésil ??", 0), AreaHeight);

    // Un drapeau (deux codes) devient « ?? » : la ligne tient pile, avec la largeur de deux `?`.
    EXPECT_EQ(layout.Compute("Brésil \U0001F1E7\U0001F1F7").lines, (Lines{"Brésil ??"}));
}

// Le nom du bandeau du haut (US-FW-009 CA-5, décision #83) : largeurs réelles d'Oswald 30 px, la police du bandeau
// (`GfxFonts::Oswald30`, comme `GfxScreen`), dalle de 800 px (`BoardPanel`). « Buzz’O’Live » y mesure 119 px : la colonne de gauche fait (800 − 119) ÷ 2 − 10 − 10 = 320 px (marge à gauche, écart avant le titre).
static const int TopBarFontSize = GfxFonts::Oswald30;
static const int PanelWidth = BoardPanel.width;
static const int PanelHeight = BoardPanel.height;

static std::string FitTheTopBarName(const std::string &name, int panelWidth = PanelWidth)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();
    return TopBarName::Fit(measurer, TopBarFontSize, TopBar::ForPlayer(name), panelWidth);
}

TEST(TopBarNameTest, TheLeftColumnIsHalfTheRoomLeftByTheTitleMinusTheMarginAndTheGapBeforeTheTitle)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();

    EXPECT_EQ(measurer.Width(TopBarName::Title, TopBarFontSize), 119);
    EXPECT_EQ(TopBarName::ColumnWidth(measurer, TopBarFontSize, TopBar::ForPlayer("Léa"), PanelWidth), 320);
}

// US-FW-009 CA-9 : la pastille de la couleur du joueur (Ø 18 px, 2,2 u de la maquette) est contre la marge, à 12 px (1,5 u) du nom ;
// le nom commence donc à 10 + 18 + 12 = 40 px avec elle, à la marge (10 px) sans elle.
TEST(TopBarNameTest, TheNameStartsAfterTheDotAndItsGapWhenThePlayerHasAColorAndAtTheMarginOtherwise)
{
    EXPECT_EQ(TopBarName::NameLeft(TopBar::ForPlayer("quiz_buzzer_02").WithPlayerColor(0x5B8DEFu)), 40);
    EXPECT_EQ(TopBarName::NameLeft(TopBar::ForPlayer("Léa")), 10);
}

// Avec la pastille, la colonne du nom perd sa largeur et son écart : 320 − 18 − 12 = 290 px (US-FW-009 CA-9).
TEST(TopBarNameTest, TheDotOfThePlayerColorAndItsGapAreTakenFromTheLeftColumn)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();

    EXPECT_EQ(TopBarName::ColumnWidth(measurer, TopBarFontSize, TopBar::ForPlayer("quiz_buzzer_02").WithPlayerColor(0x5B8DEFu), PanelWidth), 290);
    EXPECT_EQ(TopBarName::ColumnWidth(measurer, TopBarFontSize, TopBar::ForPlayer("Léa"), PanelWidth), 320);
}

// « Jean-Baptiste Dupont-Martin » (310 px) tient dans les 320 px sans pastille, plus dans les 290 px avec : « Jean-Baptiste Dupont-Ma… » mesure 288 px (US-FW-009 CA-5 et CA-9).
TEST(TopBarNameTest, ANameThatFitsWithoutTheDotIsTruncatedWithIt)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();

    EXPECT_EQ(TopBarName::Fit(measurer, TopBarFontSize, TopBar::ForPlayer("Jean-Baptiste Dupont-Martin").WithPlayerColor(0x5B8DEFu), PanelWidth), "Jean-Baptiste Dupont-Ma…");
    EXPECT_EQ(TopBarName::Fit(measurer, TopBarFontSize, TopBar::ForPlayer("Jean-Baptiste Dupont-Martin"), PanelWidth), "Jean-Baptiste Dupont-Martin");
}

TEST(TopBarNameTest, ANameThatFitsIsShownWhole)
{
    EXPECT_EQ(FitTheTopBarName("quiz_buzzer_01"), "quiz_buzzer_01");
    EXPECT_EQ(FitTheTopBarName("Jean-Baptiste Dupont-Martin"), "Jean-Baptiste Dupont-Martin"); // 310 px
}

TEST(TopBarNameTest, AnEmptyNameStaysEmpty)
{
    EXPECT_EQ(FitTheTopBarName(""), "");
}

// « Camille » mesure 81 px : la colonne vaut 81 px sur une dalle de 321 px, 80 px sur une dalle de 319 px.
TEST(TopBarNameTest, ANameExactlyAsWideAsTheColumnIsShownWhole)
{
    EXPECT_EQ(FitTheTopBarName("Camille", 321), "Camille");
}

TEST(TopBarNameTest, ANameOnePixelWiderThanTheColumnIsTruncated)
{
    EXPECT_EQ(FitTheTopBarName("Camille", 319), "Camil…");
}

TEST(TopBarNameTest, ATooWideNameIsTheLongestBeginningThatFitsWithTheEllipsis)
{
    // « Marie-Charlotte Delacroix d… » mesure 318 px, « …de… » 331 px : une lettre de plus ne tient pas.
    EXPECT_EQ(FitTheTopBarName("Marie-Charlotte Delacroix de Villeneuve"), "Marie-Charlotte Delacroix d…");
}

// Un début qui, avec « … », mesure exactement la colonne tient : la limite est incluse. « Jean-Baptiste Alexandre de L… » mesure 330 px : la colonne les fait sur une dalle de 820 px, 329 sur une dalle de 818 px (la dalle standard donne 320 px : les dalles sont choisies pour viser la limite).
TEST(TopBarNameTest, ABeginningThatWithTheEllipsisIsExactlyAsWideAsTheColumnFits)
{
    EXPECT_EQ(FitTheTopBarName("Jean-Baptiste Alexandre de La Fontaine", 820), "Jean-Baptiste Alexandre de L…");
    EXPECT_EQ(FitTheTopBarName("Jean-Baptiste Alexandre de La Fontaine", 818), "Jean-Baptiste Alexandre de …");
}

// Décision #83 : la coupure tombe juste après une espace, l'espace est gardée (« … Du … », pas « … Du… »).
// « Jean-Baptiste Alexandre de … » mesure 318 px ; le « L » suivant le porte à 330 px.
TEST(TopBarNameTest, ACutRightAfterASpaceKeepsTheSpaceBeforeTheEllipsis)
{
    EXPECT_EQ(FitTheTopBarName("Jean-Baptiste Alexandre de La Fontaine"), "Jean-Baptiste Alexandre de …");
}

// Un caractère UTF-8 de deux octets n'est jamais coupé en deux (« Éléonore-Marie Delacroix d… » mesure 311 px, « de… » 324 px).
TEST(TopBarNameTest, AnAccentedCharacterIsNeverCutInTwo)
{
    EXPECT_EQ(FitTheTopBarName("Éléonore-Marie Delacroix de Villeneuve"), "Éléonore-Marie Delacroix d…");
}

// Un caractère de trois octets que la coupure ne laisse pas passer disparaît en entier : le « — » (31 px) ne tient pas après « … Du »
// (297 px, 314 px avec « … »), alors que son premier octet seul, lu comme « â », tiendrait.
TEST(TopBarNameTest, ACharacterThatDoesNotFitIsDroppedWholeNotLeftAsItsFirstByte)
{
    EXPECT_EQ(FitTheTopBarName("Jean-Baptiste Alexandre Du—Wolf"), "Jean-Baptiste Alexandre Du…");
}

// US-FW-008 CA-10 : `GfxScreen` dessine ce texte tel quel, sans `TextLayout` ; un code que la police n'a pas y laisserait un blanc.
TEST(TopBarNameTest, ACharacterWithoutAGlyphIsShownAsAQuestionMark)
{
    EXPECT_EQ(FitTheTopBarName("Léa \U0001F600"), "Léa ?");
}

// Un code de contrôle n'est pas dessiné : il ne prend pas de place. « Camille » (81 px) remplit déjà la colonne d'une dalle de 321 px.
TEST(TopBarNameTest, AControlCodeTakesNoRoomInTheColumn)
{
    EXPECT_EQ(FitTheTopBarName("Cam\tille", 321), "Camille");
}

// Ce que `GfxScreen::DrawTextIn` fait d'un texte dans une bande de toute la largeur de la dalle (800 px) : la mise en page de `TextLayout` dans la bande moins
// la marge de `TextArea::Margin` de chaque côté, avec les largeurs réelles des trois polices.
static TextLines PlaceInAFullWidthBand(const std::string &text, int bandHeight)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();
    const TextLayout layout(measurer, PanelWidth - 2 * TextArea::Margin, bandHeight - 2 * TextArea::Margin);
    return layout.Compute(text);
}

// La zone du titre de l'écran d'ouverture (US-FW-012 CA-5) : 800 px de large moins les marges de 10 px, la hauteur de `SpeedOpeningScreen::TitleZoneHeight` moins les marges.
static TextLines PlaceInTheTitleZone(const std::string &title)
{
    return PlaceInAFullWidthBand(title, SpeedOpeningScreen::TitleZoneHeight);
}

// Nés verts (contrat de CA-5, mesures de la spec du 2026-11-22) : le titre le plus court tient sur une ligne à la plus grande taille ; un titre de 121 caractères y reste
// (quatre lignes de 64 px, 256 px sur 260, sont le plus que cette taille contienne) ; le titre de 239 caractères de la maquette `speed-01b` passe à la taille du milieu,
// sur cinq lignes (250 px sur 260). Le titre de 121 caractères de la spec n'est pas dans le dépôt : celui-ci est le nôtre, il tient sur trois lignes.
TEST(TitleZoneTest, AShortTitleIsOnOneLineAt48Pixels)
{
    const TextLines placed = PlaceInTheTitleZone("Quel est le plus long fleuve de France ?");

    EXPECT_EQ(0, placed.size);
    EXPECT_EQ(1u, placed.lines.size());
}

TEST(TitleZoneTest, ATitleOf121CharactersStaysAt48Pixels)
{
    const std::string title = "Quel navigateur portugais a mené la première expédition à faire le tour de la Terre pour le compte de l'Espagne en 1519 ?";
    ASSERT_EQ(121u, Utf8::CharacterCount(title));

    const TextLines placed = PlaceInTheTitleZone(title);

    EXPECT_EQ(0, placed.size);
    EXPECT_LE(placed.lines.size(), 4u);
}

TEST(TitleZoneTest, TheLongTitleOfTheMockupIsOnFiveLinesAt38Pixels)
{
    const std::string title =
        "Dans quel pays se trouve la ville de Tombouctou, célèbre pour ses manuscrits anciens, sa grande mosquée en terre crue et son rôle de carrefour "
        "des caravanes de sel et d'or, surnommée la cité des 333 saints et classée par l'UNESCO en 1988 ?";
    ASSERT_EQ(239u, Utf8::CharacterCount(title));

    const TextLines placed = PlaceInTheTitleZone(title);

    EXPECT_EQ(1, placed.size);
    EXPECT_EQ(5u, placed.lines.size());
}

// Le texte du bandeau d'état (US-FW-012 CA-8 et CA-9, décision #115) : « X a buzzé » en 30 px (`GfxFonts::Oswald30`, comme `GfxScreen`), sur une ligne de 780 px
// (la dalle de 800 px moins les marges de 10 px). La partie fixe, « a buzzé », mesure 85 px avec son espace ; seul le nom est tronqué.
static const int StatusBannerFontSize = GfxFonts::Oswald30;
static const char *const BuzzedSuffix = " a buzzé";

static std::string FitTheStatusBanner(const std::string &name, const std::string &fixedText = BuzzedSuffix, int panelWidth = PanelWidth)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();
    return StatusBannerText::FitName(measurer, StatusBannerFontSize, name, fixedText, panelWidth) + fixedText;
}

TEST(StatusBannerTextTest, ANameThatFitsIsFollowedByTheFixedText)
{
    EXPECT_EQ(FitTheStatusBanner("Camille"), "Camille a buzzé");
}

// 50 `W` mesurent 1100 px : avec « a buzzé » (85 px), 31 `W` tiennent (767 px) et 32 non (789 px). Dans 780 px − 85 px = 695 px, le nom garde 30 `W` et « … » (677 px) ;
// « a buzzé » reste entier. (La spec dit « 34 `W` » : ce sont 34 `M`, plus étroits ; l'écart est signalé en revue.)
TEST(StatusBannerTextTest, ATooWideNameIsTruncatedAndTheFixedTextStaysWhole)
{
    EXPECT_EQ(FitTheStatusBanner(std::string(50, 'W')), std::string(30, 'W') + "… a buzzé");
}

// Nés verts (contrat de CA-9, mesures de la décision #115) : le nom le plus long que le hub accepte (50 caractères, `MAX_NAME_LENGTH`) tient en entier en 30 px (688 px avec
// la partie fixe) ; la limite est incluse, des deux côtés : 31 `W` et un `e` mesurent 695 px, juste la place laissée par « a buzzé » (780 − 85) ; un pixel de plus (30 `W`,
// un `B` et un `m` : 696 px) est tronqué, et le `B` qui tient encore avec « … » (693 px) est gardé.
TEST(StatusBannerTextTest, ARealisticNameOf50CharactersIsShownWhole)
{
    const std::string name = "Marie-Charlotte Delacroix de Villeneuve-Bargemonte";
    ASSERT_EQ(50u, Utf8::CharacterCount(name));

    EXPECT_EQ(FitTheStatusBanner(name), name + " a buzzé");
}

TEST(StatusBannerTextTest, ANameExactlyAsWideAsTheRoomLeftByTheFixedTextIsShownWhole)
{
    const std::string name = std::string(31, 'W') + "e";

    EXPECT_EQ(FitTheStatusBanner(name), name + " a buzzé");
}

TEST(StatusBannerTextTest, ANameOnePixelWiderThanTheRoomLeftByTheFixedTextIsTruncated)
{
    const std::string name = std::string(30, 'W') + "Bm";

    EXPECT_EQ(FitTheStatusBanner(name), std::string(30, 'W') + "B… a buzzé");
}

// Le bandeau en segments (US-FW-012 CA-8 et CA-9, décisions #129 S3 et S9) : le nom d'une couleur, la partie fixe d'une autre ; sans nom (« À toi ! »), la partie fixe seule.
static ColoredText ColorTheStatusBanner(const std::string &name, const std::string &fixedText, uint32_t nameColor, uint32_t textColor, int panelWidth = PanelWidth)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();
    return StatusBannerText::Colored(measurer, StatusBannerFontSize, name, fixedText, panelWidth, nameColor, textColor);
}

TEST(StatusBannerTextTest, TheNameIsGoldAndTheFixedTextWhite)
{
    const ColoredText banner = ColorTheStatusBanner("Julien", BuzzedSuffix, Palette::Gold, Palette::White);

    EXPECT_EQ(banner, (ColoredText{{"Julien", Palette::Gold}, {" a buzzé", Palette::White}}));
}

TEST(StatusBannerTextTest, WithoutANameTheFixedTextIsAloneInItsColor)
{
    const ColoredText banner = ColorTheStatusBanner("", "À toi !", Palette::Gold, Palette::Ink);

    EXPECT_EQ(banner, (ColoredText{{"À toi !", Palette::Ink}}));
}

TEST(StatusBannerTextTest, ATooWideNameIsTruncatedInGoldAndTheFixedTextStaysWhiteAndWhole)
{
    const ColoredText banner = ColorTheStatusBanner(std::string(50, 'W'), BuzzedSuffix, Palette::Gold, Palette::White);

    EXPECT_EQ(banner, (ColoredText{{std::string(30, 'W') + "…", Palette::Gold}, {" a buzzé", Palette::White}}));
}

// Né vert (contrat de CA-9, revue) : `GfxScreen` place le texte du bandeau avec `DrawTextIn` dans 800 × 60 px, marges de 10 px retirées : une boîte de 780 × 40 px, jeu nul
// (la hauteur de ligne d'Oswald 30 px est de 40 px). Le bandeau n'est en 30 px sur une ligne que si `TextLayout` choisit ce cas ; une boîte plus haute de 10 px y mettrait
// 38 px (le bandeau dépendrait alors de la hauteur, et le texte du pied d'ouverture).
static TextLines PlaceInTheStatusBanner(const std::string &text)
{
    return PlaceInAFullWidthBand(text, StatusBannerScreen::BannerHeight);
}

TEST(StatusBannerLayoutTest, YourTurnIsOnOneLineAt30Pixels)
{
    const TextLines placed = PlaceInTheStatusBanner("À toi !");

    EXPECT_EQ(StatusBannerFontSize, placed.size);
    EXPECT_EQ(1u, placed.lines.size());
}

TEST(StatusBannerLayoutTest, TheWidestTruncatedBannerIsOnOneLineAt30Pixels)
{
    const TextLines placed = PlaceInTheStatusBanner(FitTheStatusBanner(std::string(50, 'W')));

    EXPECT_EQ(StatusBannerFontSize, placed.size);
    EXPECT_EQ(1u, placed.lines.size());
}

// Le résultat d'une question de rapidité (US-FW-013 CA-7 à CA-9, CA-11, décision #118), mesuré avec les largeurs réelles des trois polices. Nés verts (contrat de CA-7 et CA-11) : `GfxScreen` place
// le texte du bandeau d'état et le libellé « Bonne réponse » avec `DrawTextIn` dans 800 × 60 px, soit 780 × 40 px utiles : une ligne en 30 px (la même règle que le bandeau de US-FW-012 CA-8) ;
// la réponse attendue est centrée dans le reste de la bande (800 × 300 px sous le bandeau du haut, soit 780 × 280 px utiles), la plus grande taille qui tient.
static TextLines PlaceTheSpeedResultAnswer(const std::string &answer)
{
    return PlaceInAFullWidthBand(answer, PanelHeight - TopBar::Height - SpeedResultScreen::BannerHeight - SpeedResultScreen::LabelHeight);
}

class SpeedResultBannerLayoutTest : public ::testing::TestWithParam<std::string>
{
};

TEST_P(SpeedResultBannerLayoutTest, TheBannerTextIsOnOneLineAt30Pixels)
{
    const TextLines placed = PlaceInAFullWidthBand(GetParam(), SpeedResultScreen::BannerHeight);

    EXPECT_EQ(StatusBannerFontSize, placed.size);
    EXPECT_EQ(1u, placed.lines.size());
}

INSTANTIATE_TEST_SUITE_P(
    EveryVerdictAndTheWidestGain,
    SpeedResultBannerLayoutTest,
    ::testing::Values("Validé", "Validé · +1 pts", "Validé · +10 pts", "Validé · +2147483647 pts", "Raté", "Question terminée"));

TEST(SpeedResultLayoutTest, TheAnswerLabelIsOnOneLineAt30Pixels)
{
    const TextLines placed = PlaceInAFullWidthBand(DisplayState{}.AnswerLabel(), SpeedResultScreen::LabelHeight);

    EXPECT_EQ(StatusBannerFontSize, placed.size);
    EXPECT_EQ(1u, placed.lines.size());
}

TEST(SpeedResultLayoutTest, ARealisticAnswerOfFortyCharactersIsOnOneLineAtTheLargestSize)
{
    const std::string answer = "Le fleuve le plus long de France : Loire";
    ASSERT_EQ(40u, answer.size());

    const TextLines placed = PlaceTheSpeedResultAnswer(answer);

    EXPECT_EQ(0, placed.size);
    EXPECT_EQ(1u, placed.lines.size());
}

TEST(SpeedResultLayoutTest, FortyWideLettersFitTheAnswerZoneOnTwoLines)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();

    const TextLines placed = PlaceTheSpeedResultAnswer(std::string(40, 'W'));

    EXPECT_EQ(0, placed.size); // 48 px : aucune taille ne garde ce mot entier, la plus grande qui tient en hauteur reste
    EXPECT_EQ(2u, placed.lines.size());
    EXPECT_LE(HeightOf(placed, measurer), PanelHeight - TopBar::Height - SpeedResultScreen::BannerHeight - SpeedResultScreen::LabelHeight - 2 * TextArea::Margin);
}

// L'écran d'élimination (US-FW-012 CA-10, décision #118) : un texte plein écran sous le bandeau du haut, soit 780 x 400 px utiles (la dalle de 800 x 480 px moins le bandeau de 60 px et les
// marges de 10 px), mesuré avec les largeurs réelles des trois polices. Né vert (contrat de CA-10, mesure de la spec : 474 px de large en 48 px) : les deux lignes sont de même taille, la plus grande.
TEST(EliminationLayoutTest, TheEliminationScreenIsTwoLinesOfTheSameSizeAt48Pixels)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();
    const TextLayout layout(measurer, PanelWidth - 2 * TextArea::Margin, PanelHeight - TopBar::Height - 2 * TextArea::Margin);

    const TextLines placed = layout.Compute(DisplayState{}.LcdTextFor(HubMessage{"buzz_invalidated"}).Plain());

    EXPECT_EQ(0, placed.size);
    ASSERT_EQ(2u, placed.lines.size());
    EXPECT_EQ("Raté…", placed.lines[0]);
    EXPECT_EQ("Éliminé pour cette question", placed.lines[1]);
    EXPECT_EQ(474, measurer.Width(placed.lines[1], placed.size));
}

// L'écran « Buzz envoyé » (US-FW-012 CA-6, décision #118), mesuré avec les largeurs réelles des trois polices. Nés verts (contrat de CA-6 : le libellé tient sur une ligne dans 780 px,
// le disque de 120 px et son libellé tiennent dans la bande) : le libellé « En attente de confirmation » est en 38 px comme les pieds, l'en-tête de 60 px est suivi de la bande de 360 px
// où le groupe (disque, écart, ligne du libellé) est centré.
TEST(BuzzSentLayoutTest, TheWaitingLabelFitsOnOneLineAt38Pixels)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();
    const std::string label = DisplayState{}.WaitingForConfirmationText();

    EXPECT_LE(measurer.Width(label, BuzzSentScreen::LabelFontSize), PanelWidth - 2 * TextArea::Margin);
}

TEST(BuzzSentLayoutTest, TheDiscTheGapAndTheLabelFitInTheBandUnderTheHeader)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();
    const int bandHeight = PanelHeight - TopBar::Height - HeaderBand::Height;

    const int groupHeight = BuzzSentScreen::DiscDiameter + BuzzSentScreen::DiscLabelGap + measurer.LineHeight(BuzzSentScreen::LabelFontSize);

    EXPECT_LE(groupHeight, bandHeight);
}

// L'en-tête d'un résultat MCQ (US-FW-013 CA-2, CA-5), mesuré avec les largeurs réelles d'Oswald 38 px. Né vert (contrat) : « Bonne réponse : B · Votre réponse : C » tient sur une ligne
// dans les 780 px utiles de l'en-tête (la marge de 10 px de chaque côté). Mesuré le 2026-12-04 : 517 à 518 px pour les lettres A à D, 526 px pour la lettre la plus large (« W »).
// Un `player_answer` textuel de plus d'une quinzaine de caractères déborderait : le hub n'en envoie pas (une lettre de A à D, ou `null`), constat reporté (DEBTS.md).
TEST(McqResultHeaderLayoutTest, TheHeaderWithAnyChoiceLettersFitsOnOneLineAt38Pixels)
{
    const ProportionalTextMeasurer measurer = ThreeRealFonts();
    const int headerFontSize = 1; // Oswald 38 px, taille 1 de `ThreeRealFonts`
    const int usableWidth = PanelWidth - 2 * TextArea::Margin;
    for (const char correct : {'A', 'B', 'C', 'D'})
    {
        for (const char player : {'A', 'B', 'C', 'D', 'E', 'W'})
        {
            const HubMessage message = HubMessage{"question_result"}.WithCorrectAnswer(std::string(1, correct)).WithPlayerAnswer(std::string(1, player));

            const std::string header = DisplayState{}.McqResultHeaderFor(message).Plain();

            EXPECT_LE(measurer.Width(header, headerFontSize), usableWidth) << header;
        }
    }
}

// D3 et D4 (US-FW-010 CA-4, US-FW-019 CA-8, décision #128), mesurés avec les largeurs réelles des trois polices. Nés verts (contrat de la spec : « En attente du maître du jeu » 472 px et « Partie en cours » 261 px
// en 48 px) : le titre tient sur une ligne en 48 px et le sous-titre sur une ligne en 38 px, dans les 780 px de la dalle (800 px moins les marges de 10 px) ; `GfxScreen` les dessine sans les couper.
TEST(WaitingScreenLayoutTest, TheTitlesFitOnOneLineAt48PixelsAndTheSubtitlesAt38Pixels)
{
    const int usableWidth = PanelWidth - 2 * TextArea::Margin;
    const ProportionalTextMeasurer measurer = ThreeRealFonts();
    const DisplayState displayState;

    EXPECT_EQ(472, measurer.Width(displayState.WaitingForGameMasterTitle(), 0));
    EXPECT_EQ(261, measurer.Width(displayState.GameResumedTitle(), 0));
    EXPECT_LE(measurer.Width(displayState.WaitingForGameMasterSubtitle(), 1), usableWidth);
    EXPECT_LE(measurer.Width(displayState.GameResumedSubtitle(), 1), usableWidth);
}

// D5 (US-FW-019 CA-3, CA-8, décision #137 D4), mesuré avec les largeurs réelles des trois polices. Nés verts (contrat de la spec : 435 et 716 px à 48 px) : un nom de quiz de 25 ou de 40 caractères tient
// sur une ligne en 48 px dans les 780 px de la dalle ; « 1 question » (141 px, décision #155) et « N questions » en 38 px tiennent sur une ligne. La place de la pile (40 « W » sur deux lignes, 202 px ; un mot
// trop large pour 48 px en 38 px) est prouvée par `GameIntroLayoutTest` (`test_game_intro_layout`), sur la mise en page que `GfxScreen` dessine.
TEST(GameIntroTextWidthTest, AQuizNameOf25Or40CharactersFitsOnOneLineAt48PixelsAndTheQuestionCountOnOneLineAt38Pixels)
{
    const int usableWidth = PanelWidth - 2 * TextArea::Margin;
    const ProportionalTextMeasurer measurer = ThreeRealFonts();
    const DisplayState displayState;

    const std::string saison = "Culture générale saison 1";
    const std::string grand = "Grand quiz de culture générale du samedi";
    EXPECT_EQ(25u, Utf8::CharacterCount(saison));
    EXPECT_EQ(40u, Utf8::CharacterCount(grand));
    EXPECT_EQ(435, measurer.Width(saison, 0));
    EXPECT_EQ(716, measurer.Width(grand, 0));
    EXPECT_LE(measurer.Width(grand, 0), usableWidth);

    for (const int count : {1, 10, 12, 99, 100})
        EXPECT_LE(measurer.Width(displayState.QuestionCountLabel(count), 1), usableWidth);
    EXPECT_EQ(173, measurer.Width(displayState.QuestionCountLabel(12), 1));
    EXPECT_EQ(175, measurer.Width(displayState.QuestionCountLabel(10), 1));
    EXPECT_EQ(141, measurer.Width(displayState.QuestionCountLabel(1), 1)); // « 1 question » au singulier (décision #155)
}
