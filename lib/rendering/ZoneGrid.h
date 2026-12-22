#ifndef ZONE_GRID_H
#define ZONE_GRID_H

#include <cstddef>

struct ZoneRect
{
    int x;
    int y;
    int width;
    int height;

    // Vrai si les deux rectangles ont au moins un pixel commun ; bord à bord, ils n'en ont aucun.
    bool Intersects(const ZoneRect &other) const
    {
        return x < other.x + other.width && other.x < x + width && y < other.y + other.height && other.y < y + height;
    }
};

class ZoneGrid
{
public:
    // Le nombre de zones, A à D : `GfxScreen` et `ZoneStyle` (une couleur de lettre par zone) lisent ce nombre, il ne s'écrit pas ailleurs.
    static constexpr size_t ZoneCount = 4;
    // Le cadre blanc d'une zone est en retrait de 2 px de ses bords (US-FW-008 CA-13) : `GfxScreen` le dessine, ce retrait se calcule ici.
    static constexpr int FrameInset = 2;
    // Le cadre du choix du joueur (US-FW-011 CA-10, US-FW-013 CA-4, charte § 3) : 6 px d'épaisseur, posé juste à l'intérieur du trait du cadre blanc.
    static constexpr int ChoiceFrameStroke = 6;
    // L'étiquette « Ton choix » (maquette `.card .tag`) : une pilule de 36 px de haut à cheval sur le bord haut de la carte, donc 18 px au-dessus de lui, à 16 px (2 u) du bord droit de la carte ;
    // sa largeur est celle du libellé et de 11 px (1,4 u) de marge de chaque côté.
    static constexpr int ChoiceTagHeight = 36;
    static constexpr int ChoiceTagOverhang = ChoiceTagHeight / 2;
    static constexpr int ChoiceTagRightInset = 16;
    static constexpr int ChoiceTagPadding = 11;

private:
    int areaWidth;
    int areaTop;
    int areaHeight;

public:
    ZoneGrid(int areaWidth, int areaTop, int areaHeight) : areaWidth(areaWidth), areaTop(areaTop), areaHeight(areaHeight)
    {
    }

    ZoneRect At(size_t index) const
    {
        const int zoneWidth = areaWidth / 2;
        const int zoneHeight = areaHeight / 2;
        return {static_cast<int>(index % 2) * zoneWidth, areaTop + static_cast<int>(index / 2) * zoneHeight, zoneWidth, zoneHeight};
    }

    ZoneRect FrameAt(size_t index) const
    {
        const ZoneRect zone = At(index);
        return {zone.x + FrameInset, zone.y + FrameInset, zone.width - 2 * FrameInset, zone.height - 2 * FrameInset};
    }

    // Le rectangle extérieur du cadre du choix : celui du cadre blanc, retiré d'un pixel (son trait). Le cadre occupe `ChoiceFrameStroke` px vers l'intérieur.
    ZoneRect ChoiceFrameAt(size_t index) const
    {
        const ZoneRect frame = FrameAt(index);
        return {frame.x + 1, frame.y + 1, frame.width - 2, frame.height - 2};
    }

    // La pilule de l'étiquette de la carte `index`, pour un libellé large de `labelWidth` px : la même pour les quatre cartes. Elle déborde de `ChoiceTagOverhang` px au-dessus de la carte :
    // sur l'en-tête pour les cartes du haut, sur la carte du dessus pour celles du bas.
    ZoneRect ChoiceTagAt(size_t index, int labelWidth) const
    {
        const ZoneRect card = FrameAt(index);
        const int width = labelWidth + 2 * ChoiceTagPadding;
        return {card.x + card.width - ChoiceTagRightInset - width, card.y - ChoiceTagOverhang, width, ChoiceTagHeight};
    }
};

#endif
