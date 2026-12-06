#ifndef STATUS_BANNER_STYLE_H
#define STATUS_BANNER_STYLE_H

#include <cstdint>
#include "BannerStyle.h"
#include "Palette.h"
#include "ScreenModel.h"

// Comment `GfxScreen` peint l'écran d'état d'une question de rapidité (US-FW-012 CA-8 et CA-9 ; décisions #128 Q5 et Q6, #129 S3, S4 et S9) : le bandeau, la couleur du nom, celle du titre retenu et celle du pied.
// « À toi ! » est le bandeau or allumé, fixe ; le titre reste blanc, le pied « Réponds à voix haute » est lavande. « X a buzzé » est le bandeau sobre, le nom en or, le titre estompé à l'opacité unique de 0,4.
// Le modèle ne dit pas lequel des deux il porte : un nom vide est « À toi ! » (`StatusBannerScreen::name`), un nom est celui de qui a buzzé.
struct StatusBannerStyle
{
    BannerStyle banner;
    uint32_t name;   // la couleur du nom (« X a buzzé ») ; sans objet pour « À toi ! », qui n'en a pas
    uint32_t title;  // la couleur du titre retenu
    uint32_t footer; // la couleur du pied (« À toi ! » seul en a un)

    static StatusBannerStyle For(const StatusBannerScreen &screen)
    {
        if (screen.name.empty())
            return {BannerStyle::YourTurn(), Palette::Ink, Palette::White, Palette::Lavender};
        return {BannerStyle::Calm(), Palette::Gold, Palette::Dimmed(Palette::White), Palette::White};
    }
};

#endif
