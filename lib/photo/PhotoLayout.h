#ifndef PHOTO_LAYOUT_H
#define PHOTO_LAYOUT_H

#include <algorithm>
#include "JpegHeader.h"
#include "TopBar.h"

// Où la photo d'une question se dessine (US-FW-020 CA-9, maquette `pre-01-photo`) : un cadre blanc de 764 × 400 px centré sous le bandeau du haut, la photo recadrée au centre (cover)
// dans la fenêtre qu'il laisse. Le dessin se fait dans cette fenêtre (zone de découpe) à partir de `originX`, `originY`, le coin de la photo entière mise à l'échelle.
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
    int originX;
    int originY;
};

class PhotoLayout
{
public:
    static constexpr int FrameWidth = 764;
    static constexpr int FrameHeight = 400;
    static constexpr int BorderWidth = 2;

    static PhotoPlacement For(const JpegSize &photo, int screenWidth, int screenHeight)
    {
        PhotoPlacement placement{};
        placement.frameWidth = FrameWidth;
        placement.frameHeight = FrameHeight;
        placement.frameX = (screenWidth - FrameWidth) / 2;
        placement.frameY = TopBar::Height + (screenHeight - TopBar::Height - FrameHeight) / 2;
        placement.windowX = placement.frameX + BorderWidth;
        placement.windowY = placement.frameY + BorderWidth;
        placement.windowWidth = FrameWidth - 2 * BorderWidth;
        placement.windowHeight = FrameHeight - 2 * BorderWidth;
        placement.scale = std::max(static_cast<float>(placement.windowWidth) / static_cast<float>(photo.width), static_cast<float>(placement.windowHeight) / static_cast<float>(photo.height));
        const int scaledWidth = static_cast<int>(static_cast<float>(photo.width) * placement.scale);
        const int scaledHeight = static_cast<int>(static_cast<float>(photo.height) * placement.scale);
        placement.originX = placement.windowX + (placement.windowWidth - scaledWidth) / 2;
        placement.originY = placement.windowY + (placement.windowHeight - scaledHeight) / 2;
        return placement;
    }
};

#endif
