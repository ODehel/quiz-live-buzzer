#ifndef BANNER_STYLE_H
#define BANNER_STYLE_H

#include <cstdint>
#include "Palette.h"
#include "SpeedVerdict.h"

// Comment `GfxScreen` peint un bandeau d'état de 60 px (US-FW-013 CA-7 à CA-9, décisions #128 Q1 et Q6, #129 S1 et S9) : le fond, la couleur du texte et la coche de « Validé ».
struct BannerStyle
{
    uint32_t background;
    uint32_t text;
    bool check;

    static BannerStyle For(SpeedVerdict verdict)
    {
        switch (verdict)
        {
        case SpeedVerdict::Validated:
            return {Palette::Gold, Palette::Ink, true}; // l'état allumé, fixe ; le texte sur or est en encre
        case SpeedVerdict::Missed:
            return {Palette::Red, Palette::White, false};
        case SpeedVerdict::Over:
            return Calm();
        }
        return Calm(); // inatteignable : le `switch` couvre l'énumération (-Werror=switch), ce retour tait l'avertissement de fin de fonction
    }

    // « À toi ! » (US-FW-012 CA-8) : l'état allumé du clignotement, fixe (décision #128 Q6), texte en encre (décision #129 S9) ; le même fond que « Validé », sans coche.
    static BannerStyle YourTurn()
    {
        return {Palette::Gold, Palette::Ink, false};
    }

    // Le bandeau sobre : « Question terminée » et « X a buzzé » (US-FW-012 CA-9).
    static BannerStyle Calm()
    {
        return {Palette::Header, Palette::White, false};
    }
};

#endif
