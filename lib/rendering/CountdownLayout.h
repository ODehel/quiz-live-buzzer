#ifndef COUNTDOWN_LAYOUT_H
#define COUNTDOWN_LAYOUT_H

#include <string>
#include "Countdown.h"
#include "ScreenModel.h"
#include "TextMeasurer.h"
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

class CountdownLayout
{
public:
    static constexpr int RingDiameter = 44;
    static constexpr int RingStroke = 5;
    static constexpr int RingRadius = RingDiameter / 2;
    static constexpr int RingInnerRadius = RingRadius - RingStroke;
    static constexpr int Gap = 12;

    CountdownLayout(const TextMeasurer &, int)
    {
    }

    CountdownBox Compute(const Countdown &) const
    {
        return {};
    }
};

#endif
