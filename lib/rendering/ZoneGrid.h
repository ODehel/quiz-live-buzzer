#ifndef ZONE_GRID_H
#define ZONE_GRID_H

#include <cstddef>

struct ZoneRect
{
    int x;
    int y;
    int width;
    int height;
};

class ZoneGrid
{
public:
    // Le nombre de zones, A à D : `GfxScreen` et `ZoneStyle` (une couleur de lettre par zone) lisent ce nombre, il ne s'écrit pas ailleurs.
    static constexpr size_t ZoneCount = 4;
    // Le cadre blanc d'une zone est en retrait de 2 px de ses bords (US-FW-008 CA-13) : `GfxScreen` le dessine, ce retrait se calcule ici.
    static constexpr int FrameInset = 2;
    // Le cadre rouge de la zone du joueur (US-FW-013 CA-4, décision #129 S2) : 6 px d'épaisseur, posé juste à l'intérieur du trait du cadre blanc.
    static constexpr int WrongFrameStroke = 6;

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

    // Le rectangle extérieur du cadre rouge : celui du cadre blanc, retiré d'un pixel (son trait). Le rouge occupe `WrongFrameStroke` px vers l'intérieur.
    ZoneRect WrongFrameAt(size_t index) const
    {
        const ZoneRect frame = FrameAt(index);
        return {frame.x + 1, frame.y + 1, frame.width - 2, frame.height - 2};
    }
};

#endif
