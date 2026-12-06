#ifndef RELIEF_BUTTON_H
#define RELIEF_BUTTON_H

#include <array>
#include <cstdint>
#include "Palette.h"

// Le bouton rouge en relief de l'écran d'ouverture d'une question de rapidité (US-FW-012 CA-1, décisions #128 Q2 et #129 S7), dessiné par `GfxScreen` comme `.redbtn` de la maquette `speed-01-open.html`,
// aux 60 px actuels du disque. Le dessin est une pile de disques pleins (la dalle n'a ni dégradé ni ombre portée) : l'ombre, l'anneau blanc, le disque rouge, le reflet. Les mesures sont celles de la maquette
// ramenées à 60 px (anneau et ombre : 0,9 u sur 10 u, soit 5 px sur 60) ; celles du reflet (rayon, position) sont des choix de session : la maquette y met un dégradé, que la dalle ne dessine pas.
namespace ReliefButton
{
    struct Circle
    {
        int dx; // le décalage du centre par rapport au centre du disque rouge
        int dy;
        int radius;
        uint32_t color;
    };

    inline constexpr int DiscDiameter = 60;
    inline constexpr int RingStroke = 5;
    inline constexpr int ShadowDrop = 5;
    inline constexpr int ShadowPercent = 35; // `rgba(0, 0, 0, 0.35)` de la maquette

    inline constexpr int OuterRadius = DiscDiameter / 2 + RingStroke;

    // Les couches, du fond vers le dessus.
    inline constexpr std::array<Circle, 4> Layers()
    {
        return {{{0, ShadowDrop, OuterRadius, Palette::Mix(0x000000, Palette::Background, ShadowPercent)},
                 {0, 0, OuterRadius, Palette::White},
                 {0, 0, DiscDiameter / 2, Palette::Red},
                 {-9, -12, 9, Palette::ButtonHighlight}}};
    }

    // Du haut de l'anneau au bas de l'ombre.
    inline constexpr int Height()
    {
        return 2 * OuterRadius + ShadowDrop;
    }

    // L'ordonnée du centre du disque dans une bande de `bandHeight` px où le dessin entier est centré.
    inline constexpr int CenterYIn(int bandHeight)
    {
        return (bandHeight - Height()) / 2 + OuterRadius;
    }
}

#endif
