#ifndef CHOICE_CARD_LAYOUT_H
#define CHOICE_CARD_LAYOUT_H

#include <string>
#include <vector>
#include "TextLayout.h"
#include "TextMeasurer.h"
#include "ZoneGrid.h"

// Où `GfxScreen` pose la pastille et le texte d'une carte de proposition (US-FW-008 CA-9, US-FW-011 CA-2 et CA-14, décision #129 S5). La carte est la zone de 400 x 180 px, en retrait de `ZoneGrid::FrameInset` ;
// la pastille ronde est à gauche, centrée en hauteur, le texte dans la place qui reste à droite. La maquette fixe la pastille à 9 u (72 px), le retrait à 3 u (24 px) et l'écart à 2,5 u (20 px) ;
// la pastille est réductible, par pas de 8 px jusqu'à 40 px, pour que le texte le plus long des quatre cartes tienne dans les 160 px de haut de la zone (la mesure de US-FW-008 CA-9 n'a pas changé).
// Une seule pastille pour les quatre cartes, comme sur la maquette. Les coordonnées sont relatives à l'angle haut gauche de la zone.
struct ChoiceCardPlacement
{
    int badgeDiameter;
    int badgeFontSize; // l'indice de police de la lettre (`ChoiceCardLayout::LargeLetterFontSize` ou `SmallLetterFontSize`)
    ZoneRect badge;
    ZoneRect text; // la zone à donner au dessin du texte, marge de `ChoiceCardLayout::TextMargin` comprise de chaque côté
};

class ChoiceCardLayout
{
public:
    static constexpr int MaxBadge = 72;
    static constexpr int MinBadge = 40;
    static constexpr int BadgeStep = 8;
    static constexpr int SidePadding = 24;
    static constexpr int BadgeTextGap = 20;
    static constexpr int TextMargin = 10; // la marge que `GfxScreen::DrawTextIn` retire de chaque côté d'une zone de texte
    // Les polices de `GfxScreen` (indices de `ThreeRealFonts`) : la lettre de la pastille en 38 px à partir de 56 px de diamètre, en 30 px en dessous.
    static constexpr int LargeLetterFontSize = 1;
    static constexpr int SmallLetterFontSize = 2;
    static constexpr int LargeLetterMinBadge = 56;

private:
    const TextMeasurer &measurer;
    int zoneWidth;
    int zoneHeight;

public:
    ChoiceCardLayout(const TextMeasurer &measurer, int zoneWidth, int zoneHeight) : measurer(measurer), zoneWidth(zoneWidth), zoneHeight(zoneHeight)
    {
    }

    static int LetterFontSizeFor(int badgeDiameter)
    {
        return badgeDiameter >= LargeLetterMinBadge ? LargeLetterFontSize : SmallLetterFontSize;
    }

    // La plus grande pastille avec laquelle les quatre textes tiennent ; `MinBadge` si aucune ne convient (le texte déborde alors, sans rognage : constat reporté de US-FW-008 CA-9).
    ChoiceCardPlacement Place(const std::vector<std::string> &texts) const
    {
        int diameter = MaxBadge;
        while (diameter > MinBadge && !AllFit(texts, diameter))
            diameter -= BadgeStep;
        const int cardLeft = ZoneGrid::FrameInset;
        const int textLeft = cardLeft + SidePadding + diameter + BadgeTextGap;
        const int textRight = zoneWidth - ZoneGrid::FrameInset - SidePadding;
        return {diameter,
                LetterFontSizeFor(diameter),
                {cardLeft + SidePadding, (zoneHeight - diameter) / 2, diameter, diameter},
                {textLeft - TextMargin, 0, textRight - textLeft + 2 * TextMargin, zoneHeight}};
    }

private:
    bool AllFit(const std::vector<std::string> &texts, int diameter) const
    {
        const int textWidth = zoneWidth - 2 * ZoneGrid::FrameInset - 2 * SidePadding - diameter - BadgeTextGap;
        const int textHeight = zoneHeight - 2 * TextMargin;
        const TextLayout layout(measurer, textWidth, textHeight);
        for (const std::string &text : texts)
        {
            const TextLines placed = layout.Compute(text);
            if (static_cast<int>(placed.lines.size()) * measurer.LineHeight(placed.size) > textHeight)
                return false;
        }
        return true;
    }
};

#endif
