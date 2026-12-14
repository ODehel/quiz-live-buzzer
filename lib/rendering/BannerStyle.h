#ifndef BANNER_STYLE_H
#define BANNER_STYLE_H

#include <cstdint>
#include "BlinkPhase.h"
#include "Palette.h"
#include "SpeedVerdict.h"

// Comment `GfxScreen` peint un bandeau d'état de 60 px (US-FW-013 CA-7 à CA-9, décisions #128 Q1 et Q6, #129 S1 et S9) : le fond, la couleur du texte et la coche de « Validé ».
struct BannerStyle
{
    uint32_t background;
    uint32_t text;
    bool check;

    // `phase` : celle du clignotement de « Validé » (US-FW-016 CA-9) ; « Raté » et « Question terminée » ne clignotent pas (CA-5) et l'ignorent.
    static BannerStyle For(SpeedVerdict verdict, BlinkPhase phase = BlinkPhase::Lit)
    {
        switch (verdict)
        {
        case SpeedVerdict::Validated:
            return phase == BlinkPhase::Lit ? BannerStyle{Palette::Gold, Palette::Ink, true} : Off(true); // allumé : or, texte en encre ; éteint : la coche reste, blanche comme le texte
        case SpeedVerdict::Missed:
            return {Palette::Red, Palette::White, false};
        case SpeedVerdict::Over:
            return Calm();
        }
        return Calm(); // inatteignable : le `switch` couvre l'énumération (-Werror=switch), ce retour tait l'avertissement de fin de fonction
    }

    // « À toi ! » (US-FW-012 CA-8) : l'état allumé du clignotement, fixe (décision #128 Q6), texte en encre (décision #129 S9) ; le même fond que « Validé », sans coche.
    // Éteint (US-FW-016 CA-9) : le fond `#4a27d6`, le texte blanc.
    static BannerStyle YourTurn(BlinkPhase phase = BlinkPhase::Lit)
    {
        return phase == BlinkPhase::Lit ? BannerStyle{Palette::Gold, Palette::Ink, false} : Off(false);
    }

    // La phase éteinte d'un bandeau qui clignote : le fond sobre, le texte (et la coche, s'il y en a une) en blanc.
    static BannerStyle Off(bool check)
    {
        return {Palette::Header, Palette::White, check};
    }

    // Le bandeau sobre : « Question terminée » et « X a buzzé » (US-FW-012 CA-9).
    static BannerStyle Calm()
    {
        return {Palette::Header, Palette::White, false};
    }
};

#endif
