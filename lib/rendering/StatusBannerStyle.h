#ifndef STATUS_BANNER_STYLE_H
#define STATUS_BANNER_STYLE_H

#include <cstdint>
#include "BannerStyle.h"
#include "BlinkPhase.h"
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
    bool countdownOnGold = false; // le chrono du bandeau est sur l'or allumé de « À toi ! » : `CountdownStyle::OnGold`

    // `phase` : celle du clignotement de « À toi ! » (US-FW-016 CA-9) ; seul son bandeau change, « X a buzzé » ne clignote pas (CA-5).
    static StatusBannerStyle For(const StatusBannerScreen &screen, BlinkPhase phase = BlinkPhase::Lit)
    {
        if (screen.IsYourTurn())
            return {BannerStyle::YourTurn(phase), Palette::Ink, Palette::White, Palette::Lavender, phase == BlinkPhase::Lit};
        return {BannerStyle::Calm(), Palette::Gold, Palette::DimmedWhite, Palette::White};
    }
};

#endif
