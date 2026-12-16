#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "ChoiceCardLayout.h"
#include "TextLayout.h"
#include "../mocks/RealFonts.h"

namespace
{
// La zone d'une proposition : 400 x 180 px (`ZoneGrid`, sous le bandeau du haut et un en-tête de 60 px), les polices réelles de `GfxScreen`.
constexpr int ZoneWidth = 400;
constexpr int ZoneHeight = 180;
constexpr int UsableTextHeight = ZoneHeight - 2 * TextArea::Margin; // 160 px, comme avant la pastille (US-FW-008 CA-9)

std::string Repeated(const std::string &character, int count)
{
    std::string text;
    for (int i = 0; i < count; ++i)
        text += character;
    return text;
}

// Une police factice : un pixel par caractère, 40 px de ligne, une seule taille. La largeur de la place du texte se lit alors en caractères par ligne.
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
        return 40;
    }
};

struct Fixture
{
    ProportionalTextMeasurer measurer = RealFonts::Three();
    ChoiceCardLayout layout{measurer, ZoneWidth, ZoneHeight};

    ChoiceCardPlacement PlaceAlone(const std::string &text) const
    {
        return layout.Place({text, "Lyon", "Nice", "Lille"});
    }

    // La taille et les lignes que `GfxScreen` dessine dans la zone de texte de `placement` (le même `TextLayout`).
    TextLines Placed(const ChoiceCardPlacement &placement, const std::string &text) const
    {
        const TextLayout textLayout(measurer, placement.text.width - 2 * TextArea::Margin, placement.text.height - 2 * TextArea::Margin);
        return textLayout.Compute(text, LinePreference::FewestLines);
    }

    // La hauteur de ce bloc de lignes.
    int BlockHeight(const ChoiceCardPlacement &placement, const std::string &text) const
    {
        const TextLines placed = Placed(placement, text);
        return static_cast<int>(placed.lines.size()) * measurer.LineHeight(placed.size);
    }
};
}

// Mesure de la tranche 2 (décision #129 S5, US-FW-008 CA-9) : la pastille mesure 72 px (9 u de la maquette) tant que les quatre textes tiennent à côté d'elle.
TEST(ChoiceCardLayoutTest, ShortChoicesKeepTheFullBadgeOf72Pixels)
{
    Fixture f;

    const ChoiceCardPlacement placement = f.layout.Place({"Paris", "Lyon", "Nice", "Lille"});

    EXPECT_EQ(placement.badgeDiameter, ChoiceCardLayout::MaxBadge);
    EXPECT_EQ(ChoiceCardLayout::MaxBadge, 72);
}

// Pile, au pire cas des lettres larges : 40 `W` (22 px) font quatre lignes de 40 px dans les 256 px à côté de la pastille de 72 px, soit les 160 px de la zone.
TEST(ChoiceCardLayoutTest, FortyWideLettersFitNextToTheFullBadgeInExactlyTheHeightOfTheZone)
{
    Fixture f;
    const std::string wide = Repeated("W", 40);

    const ChoiceCardPlacement placement = f.PlaceAlone(wide);

    EXPECT_EQ(placement.badgeDiameter, 72);
    EXPECT_EQ(placement.text.width - 2 * TextArea::Margin, 256);
    EXPECT_EQ(f.BlockHeight(placement, wide), UsableTextHeight);
}

// Les plus longues propositions réalistes du hub (40 caractères, maquette `qcm-02e`) tiennent en trois lignes de 38 px avec la pastille pleine.
TEST(ChoiceCardLayoutTest, TheLongestRealisticChoicesKeepTheFullBadge)
{
    Fixture f;

    for (const std::string &choice : {std::string("Un pont suspendu offert par l’Angleterre"), std::string("Une réplique de la tour Eiffel à Boston")})
    {
        const ChoiceCardPlacement placement = f.PlaceAlone(choice);

        EXPECT_EQ(placement.badgeDiameter, 72) << choice;
        EXPECT_LE(f.BlockHeight(placement, choice), UsableTextHeight) << choice;
    }
}

// Vu dans les PNG de `screen-render` : « Pierre-Auguste » (259 px en 48 px, 207 en 38) ne tient pas dans les 256 px à côté de la pastille de 72 px. Le texte n'est pas coupé en 48 px (« Pierre-August / e Renoir », US-FW-008 CA-2) :
// il descend en 30 px, où « Pierre-Auguste Renoir » tient entier sur une seule ligne (moins de lignes que les deux de 38 px).
TEST(ChoiceCardLayoutTest, APainterNameTooWideAt48PixelsIsDrawnWholeOnOneLineAt30Pixels)
{
    Fixture f;
    const ChoiceCardPlacement placement = f.layout.Place({"Claude Monet", "Édouard Manet", "Pierre-Auguste Renoir", "Paul Cézanne"});

    const TextLines placed = f.Placed(placement, "Pierre-Auguste Renoir");

    EXPECT_EQ(placement.badgeDiameter, 72);
    EXPECT_EQ(placed.size, 2);
    EXPECT_EQ(placed.lines, (std::vector<std::string>{"Pierre-Auguste Renoir"}));
}

// Vu dans les PNG de `screen-render` : « Claude Monet » tient sur une ligne en 48 px, « Édouard Manet » en tenait deux en 48 px alors qu'une ligne tient en 38 px.
// Une carte préfère le moins de lignes, puis la plus grande taille : Manet passe en 38 px sur une ligne, Monet garde ses 48 px.
TEST(ChoiceCardLayoutTest, AChoiceThatFitsOnOneLineAtASmallerSizeIsNotSplitOverTwoLinesAtALargerOne)
{
    Fixture f;
    const ChoiceCardPlacement placement = f.layout.Place({"Claude Monet", "Édouard Manet", "Pierre-Auguste Renoir", "Paul Cézanne"});

    const TextLines monet = f.Placed(placement, "Claude Monet");
    const TextLines manet = f.Placed(placement, "Édouard Manet");

    EXPECT_EQ(monet.size, 0);
    EXPECT_EQ(monet.lines, (std::vector<std::string>{"Claude Monet"}));
    EXPECT_EQ(manet.size, 1);
    EXPECT_EQ(manet.lines, (std::vector<std::string>{"Édouard Manet"}));
}

// La pastille est réductible pour que le texte tienne : 40 `¼` font 5 lignes (200 px) à 72, 64 et 56 px de pastille, 4 lignes (160 px) à 48 px. Les deux côtés de la borne.
TEST(ChoiceCardLayoutTest, TheBadgeShrinksJustEnoughForFortyFractionsToFit)
{
    Fixture f;
    const std::string fractions = Repeated("¼", 40);

    const ChoiceCardPlacement placement = f.PlaceAlone(fractions);

    EXPECT_EQ(placement.badgeDiameter, 48);
    EXPECT_EQ(f.BlockHeight(placement, fractions), UsableTextHeight);
    EXPECT_FALSE(f.Placed(placement, fractions).cut);
    const ChoiceCardPlacement fullBadge = ChoiceCardLayout(f.measurer, ZoneWidth, ZoneHeight).Place({"Paris"});
    EXPECT_TRUE(f.Placed(fullBadge, fractions).cut); // avec la pastille pleine, 200 px : il aurait fallu le couper
}

// Né vert (contrat) : la pastille se réduit par pas de 8 px. Un mot de 1 100 caractères tient en 4 lignes (160 px) dès que la place du texte a 275 px, soit une pastille de 53 px au plus :
// 48 px par pas de 8 px, et non 52 px par pas de 4. Muté : `BadgeStep = 4` (survivait aux polices réelles, dont aucune proposition de test ne tombe entre deux pas).
TEST(ChoiceCardLayoutTest, TheBadgeShrinksInStepsOf8Pixels)
{
    OnePixelPerCharacter measurer;
    const ChoiceCardLayout layout(measurer, ZoneWidth, ZoneHeight);

    EXPECT_EQ(layout.Place({Repeated("x", 1100)}).badgeDiameter, 48);
}

// La taille de la pastille est commune aux quatre cartes (la maquette n'en a qu'une) : une seule proposition longue réduit les quatre.
TEST(ChoiceCardLayoutTest, OneLongChoiceShrinksTheBadgeOfAllFourCards)
{
    Fixture f;

    EXPECT_EQ(f.layout.Place({"Paris", "Lyon", Repeated("¼", 40), "Lille"}).badgeDiameter, 48);
    EXPECT_EQ(f.layout.Place({"Paris", "Lyon", "Nice", "Lille"}).badgeDiameter, 72);
}

// 40 tirets cadratins (31 px) ne tiennent pas, même avec la pastille la plus petite de 40 px (5 lignes, 200 px) : le texte est coupé par « … » aux 4 lignes qui tiennent (US-FW-008 CA-7 ; le débordement de 40 px, constat de CA-9, est soldé).
TEST(ChoiceCardLayoutTest, FortyEmDashesAreCutWithAnEllipsisWhenEvenTheSmallestBadgeLeavesNoRoom)
{
    Fixture f;
    const std::string dashes = Repeated("—", 40);

    const ChoiceCardPlacement placement = f.PlaceAlone(dashes);
    const TextLines placed = f.Placed(placement, dashes);

    EXPECT_EQ(placement.badgeDiameter, ChoiceCardLayout::MinBadge);
    EXPECT_EQ(ChoiceCardLayout::MinBadge, 40);
    EXPECT_TRUE(placed.cut);
    EXPECT_LE(f.BlockHeight(placement, dashes), UsableTextHeight);
    EXPECT_EQ(placed.lines.back().substr(placed.lines.back().size() - 3), "…");
}

// Géométrie, relative à l'angle haut gauche de la zone : la carte est en retrait de 2 px (`ZoneGrid::FrameInset`), la pastille à 24 px du bord de la carte (3 u de la maquette),
// centrée en hauteur ; le texte commence 20 px après la pastille (2,5 u) et s'arrête 24 px avant le bord droit de la carte.
TEST(ChoiceCardLayoutTest, TheBadgeSitsOnTheLeftOfTheCardAndIsCenteredInItsHeight)
{
    Fixture f;

    const ChoiceCardPlacement placement = f.layout.Place({"Paris"});

    EXPECT_EQ(placement.badge.x, 2 + 24);
    EXPECT_EQ(placement.badge.y, (180 - 72) / 2);
    EXPECT_EQ(placement.badge.width, 72);
    EXPECT_EQ(placement.badge.height, 72);
}

TEST(ChoiceCardLayoutTest, TheTextAreaIsBetweenTheBadgeAndTheRightPaddingOfTheCard)
{
    Fixture f;

    const ChoiceCardPlacement placement = f.layout.Place({"Paris"});

    // Zone de texte donnée au dessin, marge de 10 px comprise de chaque côté.
    const int left = placement.text.x + TextArea::Margin;
    const int right = placement.text.x + placement.text.width - TextArea::Margin;
    EXPECT_EQ(left, placement.badge.x + placement.badge.width + 20);
    EXPECT_EQ(right, ZoneWidth - 2 - 24);
    EXPECT_EQ(placement.text.y, 0);
    EXPECT_EQ(placement.text.height, ZoneHeight);
}

// La lettre de la pastille : la police de 38 px tant que la pastille a 56 px au moins, celle de 30 px en dessous (les deux côtés de la borne).
TEST(ChoiceCardLayoutTest, TheLetterIsDrawnInTheLargerFontOnlyOnABadgeOf56PixelsOrMore)
{
    Fixture f;

    EXPECT_EQ(f.layout.Place({"Paris"}).badgeFontSize, ChoiceCardLayout::LargeLetterFontSize);   // 72 px
    EXPECT_EQ(f.layout.Place({Repeated("¼", 40)}).badgeFontSize, ChoiceCardLayout::SmallLetterFontSize); // 48 px
    EXPECT_EQ(ChoiceCardLayout::LetterFontSizeFor(56), ChoiceCardLayout::LargeLetterFontSize);
    EXPECT_EQ(ChoiceCardLayout::LetterFontSizeFor(55), ChoiceCardLayout::SmallLetterFontSize);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
