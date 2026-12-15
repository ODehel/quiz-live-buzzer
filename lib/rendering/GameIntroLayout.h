#ifndef GAME_INTRO_LAYOUT_H
#define GAME_INTRO_LAYOUT_H

#include <string>
#include "TextArea.h"
#include "TextLayout.h"
#include "TextMeasurer.h"
#include "ZoneGrid.h"

// Où `GfxScreen` pose le nom du quiz et « N questions » sur l'écran de présentation D5 (US-FW-019 CA-3, CA-8, décision #137 D4) : le nom en blanc, puis, `NameCountGap` dessous,
// « N questions » en 38 px lavande dans sa boîte de `CountBoxHeight` ; la pile est centrée en hauteur dans la dalle sous le bandeau du haut. Les coordonnées sont relatives au haut de cette bande.
// Le nom est mis en page par `TextLayout::Compute` (US-FW-008 CA-2, CA-3), comme `DrawTextIn` le dessine : 48 px pour les noms réalistes et pour 40 « W » (deux lignes, coupés à la lettre),
// une taille plus petite pour un mot qui ne tient entier qu'à elle ; la boîte du nom a la hauteur des lignes de la taille dessinée, l'écart de 24 px est donc le même à toutes les tailles.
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

    // Le nom dispose de la bande moins les marges, l'écart et la ligne « N questions » : la pile ne sort pas de la dalle.
    GameIntroPlacement Place(const std::string &quizName) const
    {
        const TextLayout layout(measurer, bandWidth - 2 * TextArea::Margin, bandHeight - 2 * TextArea::Margin - NameCountGap - CountBoxHeight);
        const TextLines placed = layout.Compute(quizName);
        const int block = static_cast<int>(placed.lines.size()) * measurer.LineHeight(placed.size);
        const int top = (bandHeight - block - NameCountGap - CountBoxHeight) / 2;
        return {{0, top - TextArea::Margin, bandWidth, block + 2 * TextArea::Margin}, top + block + NameCountGap + CountBoxHeight / 2};
    }
};

#endif
