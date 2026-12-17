#ifndef CONFIGURATION_LAYOUT_H
#define CONFIGURATION_LAYOUT_H

#include <string>
#include "TextMeasurer.h"
#include "ZoneGrid.h"

// Où `GfxScreen` pose le titre et la carte du QR de D6 (US-FW-022 CA-5, CA-6, géométrie de la spec) : le titre en Oswald 48, `TitleCardGap` px, puis la carte blanche de `CardSize` px,
// la ligne centrée sur la largeur de la bande ; la carte centrée en hauteur dans la bande, le titre centré sur la même ordonnée. Le QR occupe la carte moins `CardPadding` de chaque côté.
// Les coordonnées sont relatives au haut de la bande, sous le bandeau du haut.
struct ConfigurationPlacement
{
    int titleX;       // le bord gauche du titre
    int titleCenterY; // l'ordonnée du centre du titre
    ZoneRect card;
    ZoneRect qr; // le carré donné à `qrcode` : le QR y est centré, à module entier
};

class ConfigurationLayout
{
public:
    static constexpr int TitleFontSize = 0; // Oswald 48 px, indice 0 de `ThreeRealFonts`
    // La maquette `start-06-config` à 8 px l'unité (`mockup.css`) : l'écart de `.center.config` (6 u), la carte `.qr` (36 u, remplissage et coins de 2,5 u).
    static constexpr int CardRadius = 20;

private:
    // Lues par `Place` seul ; les tests écrivent leurs valeurs en dur.
    static constexpr int TitleCardGap = 48;
    static constexpr int CardSize = 288;
    static constexpr int CardPadding = 20;
    const TextMeasurer &measurer;
    int bandWidth;
    int bandHeight;

public:
    ConfigurationLayout(const TextMeasurer &measurer, int bandWidth, int bandHeight) : measurer(measurer), bandWidth(bandWidth), bandHeight(bandHeight)
    {
    }

    ConfigurationPlacement Place(const std::string &title) const
    {
        const int titleWidth = measurer.Width(title, TitleFontSize);
        const int titleX = (bandWidth - (titleWidth + TitleCardGap + CardSize)) / 2;
        const int cardX = titleX + titleWidth + TitleCardGap;
        const int cardY = (bandHeight - CardSize) / 2;
        const int qrSize = CardSize - 2 * CardPadding;
        return {titleX, bandHeight / 2, {cardX, cardY, CardSize, CardSize}, {cardX + CardPadding, cardY + CardPadding, qrSize, qrSize}};
    }
};

#endif
