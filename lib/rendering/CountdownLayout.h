#ifndef COUNTDOWN_LAYOUT_H
#define COUNTDOWN_LAYOUT_H

#include <string>
#include "BoardPanel.h"
#include "Countdown.h"
#include "ScreenModel.h"
#include "TextArea.h"
#include "TextMeasurer.h"
#include "TopBar.h"
#include "ZoneGrid.h"

// Le chrono d'une question, prêt à dessiner dans l'en-tête de 60 px (US-FW-011 CA-7, CA-15) : l'anneau, puis le texte « N s » aligné à droite.
struct CountdownBox
{
    ZoneRect region; // tout ce que le chrono peint, et donc tout ce que son redessin repeint
    int ringCenterX;
    int ringCenterY;
    int textRight;   // le bord droit du texte, centré sur la même hauteur que l'anneau
    std::string text;
};

// La mise en page du chrono (choix d'Olivier du 2026-12-21, planche C) : à droite de l'en-tête et aligné sur son texte. L'anneau garde sa place quand le nombre passe de deux chiffres à un :
// la largeur de « 60 s », la plus longue valeur du hub, est réservée au texte. `GfxScreen` ne fait que dessiner ce qu'elle rend.
class CountdownLayout
{
public:
    static constexpr int RingDiameter = 44;
    static constexpr int RingStroke = 5; // 4/36 du diamètre, comme la maquette (`mockup.css`, `.ring`)
    static constexpr int RingRadius = RingDiameter / 2;
    static constexpr int RingInnerRadius = RingRadius - RingStroke;
    static constexpr int Gap = 12; // entre l'anneau et la place du texte : 1,5 u de la maquette
    static constexpr const char *LongestText = "60 s";

private:
    static constexpr int TextRight = BoardPanel.width - TextArea::Margin;
    static constexpr int MiddleY = TopBar::Height + HeaderBand::Height / 2;

    int reservedWidth;

public:
    CountdownLayout(const TextMeasurer &measurer, int fontSize) : reservedWidth(measurer.Width(LongestText, fontSize))
    {
    }

    CountdownBox Compute(const Countdown &countdown) const
    {
        const int ringCenterX = TextRight - reservedWidth - Gap - RingRadius;
        // Le cercle a son centre sur un pixel : il en couvre `RingRadius` de chaque côté, plus celui du centre.
        const ZoneRect region{ringCenterX - RingRadius, MiddleY - RingRadius, TextRight - (ringCenterX - RingRadius), 2 * RingRadius + 1};
        return {region, ringCenterX, MiddleY, TextRight, std::to_string(countdown.Seconds()) + " s"};
    }
};

#endif
