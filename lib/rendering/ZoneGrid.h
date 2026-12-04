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
    // Le cadre blanc d'une zone est en retrait de 2 px de ses bords (US-FW-008 CA-13) : `GfxScreen` le dessine, ce retrait se calcule ici.
    static constexpr int FrameInset = 2;
    // Le second cadre de la zone du joueur (US-FW-013 CA-4) est à 4 px à l'intérieur du premier.
    static constexpr int PlayerFrameGap = 4;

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

    ZoneRect PlayerFrameAt(size_t index) const
    {
        const ZoneRect frame = FrameAt(index);
        return {frame.x + PlayerFrameGap, frame.y + PlayerFrameGap, frame.width - 2 * PlayerFrameGap, frame.height - 2 * PlayerFrameGap};
    }
};

#endif
