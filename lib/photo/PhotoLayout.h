#ifndef PHOTO_LAYOUT_H
#define PHOTO_LAYOUT_H

#include <algorithm>
#include <cmath>
#include "JpegHeader.h"
#include "TopBar.h"

// Où la photo d'une question se dessine (US-FW-020 CA-9, décision #267) : entière, jamais coupée ni déformée, à la plus grande taille qui tient sous le bandeau du haut (760 × 396 px au plus) ;
// un cadre blanc la serre, centré. La fenêtre est la place de la photo dans ce cadre : `windowX`, `windowY` est son coin, et le dessin y est limité (zone de découpe).
struct PhotoPlacement
{
    int frameX;
    int frameY;
    int frameWidth;
    int frameHeight;
    int windowX;
    int windowY;
    int windowWidth;
    int windowHeight;
    float scale;
};

class PhotoLayout
{
public:
    static constexpr int MaxFrameWidth = 764;
    static constexpr int MaxFrameHeight = 400;
    static constexpr int BorderWidth = 2;

    static PhotoPlacement For(const JpegSize &photo, int screenWidth, int screenHeight)
    {
        const auto photoWidth = static_cast<float>(photo.width);
        const auto photoHeight = static_cast<float>(photo.height);
        PhotoPlacement placement{};
        placement.scale = std::min(static_cast<float>(MaxFrameWidth - 2 * BorderWidth) / photoWidth, static_cast<float>(MaxFrameHeight - 2 * BorderWidth) / photoHeight);
        placement.windowWidth = ScaledSide(photoWidth, placement.scale);
        placement.windowHeight = ScaledSide(photoHeight, placement.scale);
        placement.frameWidth = placement.windowWidth + 2 * BorderWidth;
        placement.frameHeight = placement.windowHeight + 2 * BorderWidth;
        placement.frameX = (screenWidth - placement.frameWidth) / 2;
        placement.frameY = TopBar::Height + (screenHeight - TopBar::Height - placement.frameHeight) / 2;
        placement.windowX = placement.frameX + BorderWidth;
        placement.windowY = placement.frameY + BorderWidth;
        return placement;
    }

private:
    // Au pixel le plus proche, et au moins un : une photo très allongée garde une trace à l'écran.
    static int ScaledSide(float side, float scale)
    {
        return std::max(1, static_cast<int>(std::lround(side * scale)));
    }
};

#endif
