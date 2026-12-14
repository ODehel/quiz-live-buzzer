#ifndef SCREEN_H
#define SCREEN_H

#include "BlinkPhase.h"
#include "ScreenModel.h"
#include "TopBar.h"

// Couture vers l'écran : le bandeau du haut et le modèle disent *quoi* montrer, l'implémentation décide du dessin.
class Screen
{
public:
    virtual ~Screen() = default;
    virtual void Display(const TopBar &topBar, const ScreenModel &screenModel) = 0;
    // Le redessin d'une région (US-FW-016 CA-8) : la seule carte de la zone en évidence de `screenModel`, déjà affiché, dans la phase `phase` ; ni le reste de l'écran, ni les zones tactiles.
    virtual void RedrawHighlightedZone(const MarkedZonesScreen &screenModel, BlinkPhase phase) = 0;
    // Le redessin du bandeau d'état de 800 × 60 px de `screenModel`, déjà affiché, dans la phase `phase` (US-FW-016 CA-8, CA-9) : « À toi ! » ou le bandeau d'un résultat de rapidité ; ni le reste de l'écran.
    virtual void RedrawBanner(const StatusBannerScreen &screenModel, BlinkPhase phase) = 0;
    virtual void RedrawBanner(const SpeedResultScreen &screenModel, BlinkPhase phase) = 0;
};

#endif
