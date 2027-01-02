#ifndef REACTION_PLAYER_H
#define REACTION_PLAYER_H

#include <optional>
#include <utility>
#include <vector>
#include "CharacterModel.h"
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
    // Lu à chaque réaction : la configuration du buzzer n'est chargée qu'après la construction (CA-9).
    const CharacterModel &character;

    // L'écran qui attend la fin de la réaction, avec le bandeau du haut de sa réception. Son départ est l'heure du premier tour qui suit : celle, lue avant le réseau, du tour où le message est arrivé (US-FW-016 CA-3).
    struct WaitingForTheEnd
    {
        TopBar topBar;
        ScreenModel screenModel;
        std::optional<unsigned long> startedAt = std::nullopt;
    };

    std::optional<Situation> requested;
    std::optional<WaitingForTheEnd> waiting;

public:
    // La même pour les dix réactions (CA-5). Un multiple de la période du clignotement (1000 ms, US-FW-016 CA-4) : l'écran qui attendait paraît allumé.
    static constexpr unsigned long DurationMilliseconds = 2000;

    ReactionPlayer(Screen &screen, RegionRedrawer &regionRedrawer, ReactionDisplay &reactionDisplay, RandomSource &randomSource, const CharacterModel &character)
        : screen(screen), regionRedrawer(regionRedrawer), reactionDisplay(reactionDisplay), randomSource(randomSource), character(character)
    {
    }

    void ReactBeforeTheNextScreen(Situation situation) override
    {
        requested = situation;
    }

    void Display(const TopBar &topBar, const ScreenModel &screenModel) override
    {
        waiting.reset();
        const std::optional<Situation> situation = std::exchange(requested, std::nullopt);
        if (situation && reactionDisplay.ShowReaction(topBar, Draw(*situation)))
            waiting = WaitingForTheEnd{topBar, screenModel};
        else
            screen.Display(topBar, screenModel);
    }

    void Animate(unsigned long nowMilliseconds) override
    {
        if (!waiting)
            return;
        if (!waiting->startedAt)
            waiting->startedAt = nowMilliseconds;
        if (nowMilliseconds - *waiting->startedAt < DurationMilliseconds)
            return;
        const WaitingForTheEnd ended = *std::exchange(waiting, std::nullopt);
        screen.Display(ended.topBar, ended.screenModel);
    }

    // Parmi les écrans qui attendent une réaction, seuls la bonne réponse d'un QCM et « Validé » sont redessinés par région ; aucun n'a de chrono qui décompte.
    void RedrawHighlightedZone(const MarkedZonesScreen &screenModel, BlinkPhase phase) override
    {
        if (!waiting)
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
        if (!waiting)
            regionRedrawer.RedrawBanner(screenModel, phase);
    }

private:
    Reaction Draw(Situation situation)
    {
        const std::vector<Reaction> reactions = Reactions::For(situation, character);
        return reactions[randomSource.Below(reactions.size())];
    }
};

#endif
