#ifndef REACTION_REQUESTS_H
#define REACTION_REQUESTS_H

#include "Situation.h"

// Demande une réaction du personnage (US-FW-014 CA-3, CA-4) ; `LcdRenderer` la demande juste avant d'afficher l'écran du résultat ou de l'élimination.
class ReactionRequests
{
public:
    virtual ~ReactionRequests() = default;

    // Le personnage réagit à `situation` avant le prochain écran affiché.
    virtual void ReactBeforeTheNextScreen(Situation situation) = 0;
};

#endif
