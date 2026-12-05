#ifndef QUESTION_TITLE_LAYOUT_H
#define QUESTION_TITLE_LAYOUT_H

#include <algorithm>
#include <string>
#include "TextLayout.h"
#include "TextMeasurer.h"
#include "ZoneGrid.h"

// Où `GfxScreen` pose la pastille « Question N » et le titre de l'écran de `question_title` (US-FW-011 CA-1, US-FW-008 CA-6, décision #129 S6) : la pastille (`.chip` de `qcm-01-title.html`, or, texte en encre)
// au-dessus du titre, le groupe centré en hauteur dans la dalle sous le bandeau du haut, chaque élément centré en largeur. La pastille mesure 50 px de haut (le libellé en Oswald 30 px, 40 px de ligne, entre deux
// retraits de 5 px) et son écart au titre est de 24 px (3 u) : le titre dispose alors de 780 x 326 px (la dalle utile de 780 x 400 px moins 74 px). Les coordonnées sont relatives à l'angle haut gauche de la dalle sous le bandeau.
struct QuestionTitlePlacement
{
    ZoneRect pill;
    int pillFontSize; // l'indice de police du libellé de la pastille
    ZoneRect title;   // la zone à donner au dessin du titre, marge de `QuestionTitleLayout::TextMargin` comprise de chaque côté ; sa hauteur est celle du bloc de lignes
};

class QuestionTitleLayout
{
public:
    static constexpr int PillHeight = 50;
    static constexpr int PillSidePadding = 20; // 2,5 u de la maquette
    static constexpr int PillTitleGap = 24;    // 3 u
    static constexpr int PillFontSize = 2;     // Oswald 30 px, indice 2 de `ThreeRealFonts`
    static constexpr int TextMargin = 10;      // la marge que `GfxScreen::DrawTextIn` retire de chaque côté d'une zone de texte

private:
    const TextMeasurer &measurer;
    int bandWidth;
    int bandHeight;

public:
    QuestionTitleLayout(const TextMeasurer &measurer, int bandWidth, int bandHeight) : measurer(measurer), bandWidth(bandWidth), bandHeight(bandHeight)
    {
    }

    // Le titre est mis en page dans la place qui reste sous la pastille ; la zone rendue a la hauteur de son bloc, que `DrawTextIn` centre sans changer de taille ni de lignes.
    // Un titre trop haut pour la place (250 caractères larges : constat reporté de US-FW-008 CA-7) déborde en bas de la dalle : la pastille ne remonte pas sous le bandeau du haut.
    QuestionTitlePlacement Place(const std::string &label, const std::string &title) const
    {
        const int titleAreaHeight = bandHeight - 2 * TextMargin - PillHeight - PillTitleGap;
        const TextLayout layout(measurer, bandWidth - 2 * TextMargin, titleAreaHeight);
        const TextLines placed = layout.Compute(title);
        const int block = static_cast<int>(placed.lines.size()) * measurer.LineHeight(placed.size);
        const int group = PillHeight + PillTitleGap + block;
        const int top = std::max(0, (bandHeight - group) / 2);
        const int pillWidth = measurer.Width(label, PillFontSize) + 2 * PillSidePadding;
        return {{(bandWidth - pillWidth) / 2, top, pillWidth, PillHeight},
                PillFontSize,
                {0, top + PillHeight + PillTitleGap - TextMargin, bandWidth, block + 2 * TextMargin}};
    }
};

#endif
