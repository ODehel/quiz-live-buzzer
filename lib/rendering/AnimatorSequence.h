#ifndef ANIMATOR_SEQUENCE_H
#define ANIMATOR_SEQUENCE_H

#include "ScreenAnimator.h"

// Deux animateurs pour un même tour de `loop()`, dans l'ordre : ce que le premier affiche, le second l'anime à la même heure
// (la fin d'une réaction pose le résultat, puis `RetainingScreen` en règle la phase : US-FW-014 CA-5).
class AnimatorSequence : public ScreenAnimator
{
private:
    ScreenAnimator &first;
    ScreenAnimator &second;

public:
    AnimatorSequence(ScreenAnimator &first, ScreenAnimator &second) : first(first), second(second)
    {
    }

    void Animate(unsigned long nowMilliseconds) override
    {
        first.Animate(nowMilliseconds);
        second.Animate(nowMilliseconds);
    }
};

#endif
