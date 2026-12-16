#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "ColoredText.h"
#include "GlyphFilter.h"
#include "Palette.h"

TEST(ColoredTextTest, APlainTextIsOneWhiteSegment)
{
    const ColoredText text("Question 1");
    EXPECT_EQ(text.Segments(), (std::vector<TextSegment>{{"Question 1", Palette::White}}));
    EXPECT_EQ(text.Plain(), "Question 1");
}

TEST(ColoredTextTest, AnEmptyTextHasNoSegmentAndIsEmpty)
{
    const ColoredText text("");
    EXPECT_TRUE(text.Segments().empty());
    EXPECT_TRUE(text.empty());
    EXPECT_EQ(text, ColoredText{});
}

TEST(ColoredTextTest, ThePlainTextOfSegmentsJoinsThemInOrder)
{
    const ColoredText text{{"Bonne réponse : ", Palette::White}, {"B", Palette::Gold}};
    EXPECT_EQ(text.Plain(), "Bonne réponse : B");
    EXPECT_FALSE(text.empty());
}

TEST(ColoredTextTest, TwoTextsWithTheSameWordsButAnotherColorAreNotEqual)
{
    EXPECT_NE((ColoredText{{"B", Palette::Gold}}), (ColoredText{{"B", Palette::Pink}}));
    EXPECT_EQ((ColoredText{{"B", Palette::Gold}}), (ColoredText{{"B", Palette::Gold}}));
}

TEST(ColoredTextTest, ATextConvertsImplicitlyFromAStringAndFromALiteral)
{
    const std::string name = "Camille";
    const ColoredText fromString = name;
    const ColoredText fromLiteral = "Camille";
    EXPECT_EQ(fromString, fromLiteral);
}

// Les lignes sont celles que `TextLayout` met en page : chacune est découpée dans les segments qu'elle recouvre.
TEST(ColoredTextSplitTest, EachLineKeepsTheColorOfTheSegmentItIsCutFrom)
{
    const ColoredText text{{"Raté…\n", Palette::Pink}, {"Éliminé pour cette question", Palette::Lavender}};
    const std::vector<std::vector<TextSegment>> lines = text.Split({"Raté…", "Éliminé pour cette question"});
    ASSERT_EQ(lines.size(), 2u);
    EXPECT_EQ(lines[0], (std::vector<TextSegment>{{"Raté…", Palette::Pink}}));
    EXPECT_EQ(lines[1], (std::vector<TextSegment>{{"Éliminé pour cette question", Palette::Lavender}}));
}

TEST(ColoredTextSplitTest, ALineThatCrossesSegmentsIsMadeOfOnePieceEach)
{
    const ColoredText text{{"Bonne réponse : ", Palette::White}, {"B", Palette::Gold}, {" · Votre réponse : ", Palette::White}, {"C", Palette::Pink}};
    const std::vector<std::vector<TextSegment>> lines = text.Split({"Bonne réponse : B · Votre réponse : C"});
    ASSERT_EQ(lines.size(), 1u);
    EXPECT_EQ(lines[0], text.Segments());
}

// Une ligne repliée perd l'espace où elle a été coupée : la ligne suivante commence plus loin dans le texte.
TEST(ColoredTextSplitTest, ASpaceDroppedAtAWrapIsNotDrawnAndTheNextLineStartsAtItsOwnWord)
{
    const ColoredText text{{"ab ", Palette::White}, {"cd", Palette::Gold}};
    const std::vector<std::vector<TextSegment>> lines = text.Split({"ab", "cd"});
    ASSERT_EQ(lines.size(), 2u);
    EXPECT_EQ(lines[0], (std::vector<TextSegment>{{"ab", Palette::White}}));
    EXPECT_EQ(lines[1], (std::vector<TextSegment>{{"cd", Palette::Gold}}));
}

TEST(ColoredTextSplitTest, APlainTextSplitsIntoWhitePieces)
{
    const std::vector<std::vector<TextSegment>> lines = ColoredText("a\nb").Split({"a", "b"});
    ASSERT_EQ(lines.size(), 2u);
    EXPECT_EQ(lines[1], (std::vector<TextSegment>{{"b", Palette::White}}));
}

TEST(ColoredTextSplitTest, NoLineGivesNoPiece)
{
    EXPECT_TRUE(ColoredText("abc").Split({}).empty());
}

// `TextLayout` remplace les codes sans glyphe avant de couper : le texte colorié doit être filtré de même pour que `Split` retrouve ses lignes.
TEST(ColoredTextFilteredTest, ACodeWithoutGlyphBecomesAQuestionMarkInItsOwnSegment)
{
    const ColoredText text{{"Votre réponse : ", Palette::White}, {"Σ", Palette::Pink}};
    EXPECT_EQ(text.WithoutMissingGlyphs(), (ColoredText{{"Votre réponse : ", Palette::White}, {"?", Palette::Pink}}));
}

TEST(ColoredTextFilteredTest, ATextOfDrawnCodesIsUnchanged)
{
    const ColoredText text{{"Raté…\n", Palette::Pink}, {"Éliminé", Palette::Lavender}};
    EXPECT_EQ(text.WithoutMissingGlyphs(), text);
}

TEST(ColoredTextFilteredTest, TheFilteredPlainTextIsTheOneTheLayoutLaysOut)
{
    const ColoredText text{{"a", Palette::White}, {"Σ\u0001b", Palette::Gold}};
    EXPECT_EQ(text.WithoutMissingGlyphs().Plain(), GlyphFilter::ReplaceCodesWithoutGlyph(text.Plain()));
}

// La mise en page coupe un texte trop haut : sa dernière ligne finit par « … », que le texte n'a pas (US-FW-008 CA-7). Le morceau garde le début de la ligne, avec sa couleur, et le « … » prend celle du dernier morceau.
TEST(ColoredTextSplitTest, ACutLineKeepsItsBeginningAndItsColorAndEndsWithTheEllipsis)
{
    const ColoredText text{{"Premier ", Palette::White}, {"deuxième mot", Palette::Gold}};

    const auto pieces = text.Split({"Premier", "deuxi…"});

    ASSERT_EQ(pieces.size(), 2u);
    EXPECT_EQ(pieces[0], (std::vector<TextSegment>{{"Premier", Palette::White}}));
    EXPECT_EQ(pieces[1], (std::vector<TextSegment>{{"deuxi", Palette::Gold}, {"…", Palette::Gold}}));
}

// Un texte qui finit lui-même par « … » (« Raté… ») n'est pas une ligne coupée : la ligne est retrouvée telle quelle.
TEST(ColoredTextSplitTest, ALineThatEndsWithAnEllipsisOfTheTextIsFoundAsItIs)
{
    const ColoredText text{{"Raté", Palette::Pink}, {"…", Palette::Lavender}};

    EXPECT_EQ(text.Split({"Raté…"})[0], (std::vector<TextSegment>{{"Raté", Palette::Pink}, {"…", Palette::Lavender}}));
}

// Né vert (contrat) : deux lignes identiques d'un texte, de couleurs différentes, ne se confondent pas : chaque ligne est cherchée après la précédente. Muté : `cursor = end` remplacé par `cursor = begin` -> rouge.
TEST(ColoredTextSplitTest, TwoIdenticalLinesKeepTheirOwnColor)
{
    const ColoredText text{{"ab\n", Palette::Pink}, {"ab", Palette::Lavender}};
    const std::vector<std::vector<TextSegment>> lines = text.Split({"ab", "ab"});
    ASSERT_EQ(lines.size(), 2u);
    EXPECT_EQ(lines[0], (std::vector<TextSegment>{{"ab", Palette::Pink}}));
    EXPECT_EQ(lines[1], (std::vector<TextSegment>{{"ab", Palette::Lavender}}));
}

// `TextLayout::Wrap` réduit les espaces multiples à un seul : la ligne rendue n'est plus une sous-chaîne du texte, et le texte doit rester affiché avec ses couleurs.
TEST(ColoredTextSplitTest, ATextWithRepeatedSpacesStaysDisplayedWithItsColors)
{
    const ColoredText text{{"La  Loire  ", Palette::Pink}, {"et   le Rhone", Palette::Lavender}};
    const std::vector<std::vector<TextSegment>> lines = text.Split({"La Loire et le Rhone"});
    ASSERT_EQ(lines.size(), 1u);
    ASSERT_FALSE(lines[0].empty());
    std::string drawn;
    for (const TextSegment &piece : lines[0])
        drawn += piece.text;
    EXPECT_EQ(lines[0].front().color, Palette::Pink);
    EXPECT_EQ(lines[0].back().color, Palette::Lavender);
    EXPECT_NE(drawn.find("Loire"), std::string::npos);
    EXPECT_NE(drawn.find("Rhone"), std::string::npos);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
