#ifndef REACTION_PLAYER_H
#define REACTION_PLAYER_H

#include <optional>
#include "RandomSource.h"
#include "ReactionDisplay.h"
#include "ReactionRequests.h"
#include "RegionRedrawer.h"
#include "Screen.h"
#include "ScreenAnimator.h"

// Joue une réaction du personnage devant l'écran qui suit (US-FW-014 CA-3 à CA-7), posé au bout de `DurationMilliseconds`. Décorateur placé contre la dalle, sous `RetainingScreen` et `TappableZonesScreen` :
// eux ont déjà reçu l'écran qui attend, donc les zones tactiles sont inactives (CA-8) et une coupure pendant la réaction atténue cet écran, pas l'image (US-FW-015 CA-5).
// Tout autre écran, quel qu'en soit le producteur (message, appui local, coupure, refus du login), remplace la réaction et l'écran qui attendait (CA-6). Les redessins partiels de l'écran qui attend sont retenus avec lui.
class ReactionPlayer : public Screen, public RegionRedrawer, public ScreenAnimator, public ReactionRequests
{
private:
    Screen &screen;
    RegionRedrawer &regionRedrawer;
    ReactionDisplay &reactionDisplay;
    RandomSource &randomSource;

public:
    // La même pour les dix réactions (CA-5). Un multiple de la période du clignotement (1000 ms, US-FW-016 CA-4) : l'écran qui attendait paraît allumé.
    static constexpr unsigned long DurationMilliseconds = 2000;

    ReactionPlayer(Screen &screen, RegionRedrawer &regionRedrawer, ReactionDisplay &reactionDisplay, RandomSource &randomSource)
        : screen(screen), regionRedrawer(regionRedrawer), reactionDisplay(reactionDisplay), randomSource(randomSource)
    {
    }

    void ReactBeforeTheNextScreen(Situation) override
    {
    }

    void Display(const TopBar &topBar, const ScreenModel &screenModel) override
    {
        screen.Display(topBar, screenModel);
    }

    void Animate(unsigned long) override
    {
    }

    void RedrawHighlightedZone(const MarkedZonesScreen &screenModel, BlinkPhase phase) override
    {
        regionRedrawer.RedrawHighlightedZone(screenModel, phase);
    }

    void RedrawCountdown(const ZonesScreen &screenModel) override
    {
        regionRedrawer.RedrawCountdown(screenModel);
    }

    void RedrawCountdown(const MarkedZonesScreen &screenModel, BlinkPhase phase) override
    {
        regionRedrawer.RedrawCountdown(screenModel, phase);
    }

    void RedrawCountdown(const SpeedOpeningScreen &screenModel) override
    {
        regionRedrawer.RedrawCountdown(screenModel);
    }

    void RedrawBanner(const StatusBannerScreen &screenModel, BlinkPhase phase) override
    {
        regionRedrawer.RedrawBanner(screenModel, phase);
    }

    void RedrawBanner(const SpeedResultScreen &screenModel, BlinkPhase phase) override
    {
        regionRedrawer.RedrawBanner(screenModel, phase);
    }
};

#endif
