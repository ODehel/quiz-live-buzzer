#ifndef REGION_REDRAWER_H
#define REGION_REDRAWER_H

#include "BlinkPhase.h"
#include "ScreenModel.h"

// Couture vers le redessin d'une région de l'écran (US-FW-016 CA-8) : seul l'animateur (`RetainingScreen`) la consomme ; les producteurs d'écran n'ont que `Screen`.
class RegionRedrawer
{
public:
    virtual ~RegionRedrawer() = default;
    // La seule carte de la zone en évidence de `screenModel`, déjà affiché, dans la phase `phase` ; ni le reste de l'écran, ni les zones tactiles.
    virtual void RedrawHighlightedZone(const MarkedZonesScreen &screenModel, BlinkPhase phase) = 0;
    // La seule région du chrono de l'en-tête de `screenModel`, déjà affiché, à sa valeur `countdown` (US-FW-011 CA-15) ; ni le reste de l'écran, ni les zones tactiles.
    virtual void RedrawCountdown(const ZonesScreen &screenModel) = 0;
    // Après la réponse : `phase` est celle du clignotement de la zone en évidence, dont l'étiquette « Ton choix » peut passer devant le chrono.
    virtual void RedrawCountdown(const MarkedZonesScreen &screenModel, BlinkPhase phase) = 0;
    // Le chrono de l'en-tête de l'écran d'ouverture d'une question de rapidité (US-FW-012 CA-3) : même région que celui des propositions, sur le fond de l'en-tête de l'ouverture ; ni le texte, ni le trait, ni le reste.
    virtual void RedrawCountdown(const SpeedOpeningScreen &screenModel) = 0;
    // Le bandeau d'état de 800 × 60 px de `screenModel`, déjà affiché, dans la phase `phase` (US-FW-016 CA-8, CA-9) : « À toi ! » ou le bandeau d'un résultat de rapidité ; ni le reste de l'écran.
    virtual void RedrawBanner(const StatusBannerScreen &screenModel, BlinkPhase phase) = 0;
    virtual void RedrawBanner(const SpeedResultScreen &screenModel, BlinkPhase phase) = 0;
};

#endif
