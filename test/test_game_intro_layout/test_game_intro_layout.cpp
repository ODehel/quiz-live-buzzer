#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "BoardPanel.h"
#include "GameIntroLayout.h"
#include "TextArea.h"
#include "TextLayout.h"
#include "TopBar.h"
#include "../mocks/RealFonts.h"

namespace
{
// La dalle sous le bandeau du haut : 800 x 420 px, les polices réelles de `GfxScreen` (taille 0 : Oswald 48 px, 64 px de ligne).
constexpr int BandWidth = BoardPanel.width;
constexpr int BandHeight = BoardPanel.height - TopBar::Height;

std::string Repeated(const std::string &character, int count)
{
    std::string text;
    for (int i = 0; i < count; ++i)
        text += character;
    return text;
}

struct Fixture
{
    ProportionalTextMeasurer measurer = RealFonts::Three();
    GameIntroLayout layout{measurer, BandWidth, BandHeight};

    // Ce que `GfxScreen` dessine dans la zone du nom de `placement` : le même `TextLayout::Compute`, marge de 10 px retirée.
    TextLines Drawn(const GameIntroPlacement &placement, const std::string &quizName) const
    {
        const TextLayout textLayout(measurer, placement.name.width - 2 * TextArea::Margin, placement.name.height - 2 * TextArea::Margin);
        return textLayout.Compute(quizName);
    }
};
}

// Un nom réaliste en 48 px sur une ligne (64 px) : la pile de 138 px (64 + 24 + 50) est centrée dans les 420 px, « N questions » 24 px sous le nom.
TEST(GameIntroLayoutTest, ARealisticNameIsDrawnAt48PixelsOnOneLineAndTheCountIs24PixelsBelow)
{
    Fixture f;
    const std::string name = "Culture générale saison 1";

    const GameIntroPlacement placement = f.layout.Place(name);

    EXPECT_EQ(placement.name.x, 0);
    EXPECT_EQ(placement.name.width, BandWidth);
    EXPECT_EQ(placement.name.y + TextArea::Margin, 141);
    EXPECT_EQ(placement.name.height - 2 * TextArea::Margin, 64);
    EXPECT_EQ(placement.countCenterY, 141 + 64 + 24 + 50 / 2);
    const TextLines drawn = f.Drawn(placement, name);
    EXPECT_EQ(drawn.size, 0);
    EXPECT_EQ(drawn.lines, std::vector<std::string>{name});
}

// 40 « W » (US-FW-019 CA-3), un mot qu'aucune taille ne garde entier (1 400, 1 120 et 880 px pour 780) : 48 px sur deux lignes (128 px), la pile de 202 px centrée.
TEST(GameIntroLayoutTest, TheWidestNameIsDrawnAt48PixelsOnTwoLinesAndTheCountIs24PixelsBelow)
{
    Fixture f;
    const std::string widest = Repeated("W", 40);

    const GameIntroPlacement placement = f.layout.Place(widest);

    EXPECT_EQ(placement.name.y + TextArea::Margin, 109);
    EXPECT_EQ(placement.name.height - 2 * TextArea::Margin, 128);
    EXPECT_EQ(placement.countCenterY, 109 + 128 + 24 + 50 / 2);
    const TextLines drawn = f.Drawn(placement, widest);
    EXPECT_EQ(drawn.size, 0);
    ASSERT_EQ(drawn.lines.size(), 2u);
    EXPECT_EQ(drawn.lines[0] + drawn.lines[1], widest); // coupés à la lettre, aucun caractère rogné
}

// Un nom en un seul mot trop large pour une ligne en 48 px (798 px pour 780) mais pas en 38 px (623 px) : dessiné entier en 38 px sur une ligne (50 px, US-FW-008 CA-2), la boîte suit
// cette taille et « N questions » reste 24 px sous le nom (pile de 124 px centrée), au lieu d'une boîte de deux lignes de 48 px vides à moitié (US-FW-019 CA-8, choix d'Olivier du 2026-12-15).
TEST(GameIntroLayoutTest, ANameInOneWordTooWideAt48PixelsIsDrawnWholeAt38PixelsAndTheCountIs24PixelsBelow)
{
    Fixture f;
    const std::string name = "CULTURE_GENERALE_SAISON_1_SAMEDI_SOIR";

    const GameIntroPlacement placement = f.layout.Place(name);

    EXPECT_EQ(placement.name.y + TextArea::Margin, 148);
    EXPECT_EQ(placement.name.height - 2 * TextArea::Margin, 50);
    EXPECT_EQ(placement.countCenterY, 148 + 50 + 24 + 50 / 2);
    const TextLines drawn = f.Drawn(placement, name);
    EXPECT_EQ(drawn.size, 1);
    EXPECT_EQ(drawn.lines, std::vector<std::string>{name});
}

// Borne de la hauteur du nom (au-delà des 40 caractères que le hub envoie, US-008 CA-3) : le nom dispose des 326 px que laissent les marges, l'écart et la ligne « N questions » (420 - 20 - 24 - 50).
// 45 mots « WW » font 5 lignes en 48 px (320 px) et gardent 48 px ; 46 en font 6 (384 px) et passent en 38 px (4 lignes, 200 px) : la pile ne sort pas de la dalle.
TEST(GameIntroLayoutTest, TheNameKeeps48PixelsWhileItFitsAboveTheCountAndTakes38PixelsBeyond)
{
    Fixture f;
    std::string fiveLines = "WW";
    for (int word = 1; word < 45; ++word)
        fiveLines += " WW";
    const std::string sixLines = fiveLines + " WW";

    const GameIntroPlacement atTheBound = f.layout.Place(fiveLines);
    const GameIntroPlacement beyond = f.layout.Place(sixLines);

    EXPECT_EQ(atTheBound.name.height - 2 * TextArea::Margin, 5 * 64);
    EXPECT_EQ(f.Drawn(atTheBound, fiveLines).size, 0);
    EXPECT_EQ(beyond.name.height - 2 * TextArea::Margin, 4 * 50);
    EXPECT_EQ(f.Drawn(beyond, sixLines).size, 1);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
