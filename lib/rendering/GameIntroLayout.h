#ifndef GAME_INTRO_LAYOUT_H
#define GAME_INTRO_LAYOUT_H

#include <string>
#include "GlyphFilter.h"
#include "TextArea.h"
#include "TextLayout.h"
#include "TextMeasurer.h"
#include "ZoneGrid.h"

// Où `GfxScreen` pose le nom du quiz et « N questions » sur l'écran de présentation D5 (US-FW-019 CA-3, CA-8, décision #137 D4) : le nom en blanc, puis, `NameCountGap` dessous,
// « N questions » en 38 px lavande dans sa boîte de `CountBoxHeight` ; la pile est centrée en hauteur dans la dalle sous le bandeau du haut. Les coordonnées sont relatives au haut de cette bande.
struct GameIntroPlacement
{
    ZoneRect name;    // la zone à donner au dessin du nom, marge de `TextArea::Margin` comprise de chaque côté ; sa hauteur est celle du bloc de lignes
    int countCenterY; // l'ordonnée du centre de la ligne « N questions »
};

class GameIntroLayout
{
public:
    static constexpr int NameCountGap = 24;   // `GfxScreen::stackGap`
    static constexpr int CountBoxHeight = 50; // `GfxScreen::lineBoxHeight`, une ligne en 38 px

private:
    const TextMeasurer &measurer;
    int bandWidth;
    int bandHeight;

public:
    GameIntroLayout(const TextMeasurer &measurer, int bandWidth, int bandHeight) : measurer(measurer), bandWidth(bandWidth), bandHeight(bandHeight)
    {
    }

    GameIntroPlacement Place(const std::string &quizName) const
    {
        const TextLayout layout(measurer, bandWidth - 2 * TextArea::Margin, bandHeight - 2 * TextArea::Margin);
        const int lineCount = static_cast<int>(layout.Wrap(GlyphFilter::ReplaceCodesWithoutGlyph(quizName), 0).size());
        const int block = lineCount * measurer.LineHeight(0);
        const int top = (bandHeight - block - NameCountGap - CountBoxHeight) / 2;
        return {{0, top - TextArea::Margin, bandWidth, block + 2 * TextArea::Margin}, top + block + NameCountGap + CountBoxHeight / 2};
    }
};

#endif
