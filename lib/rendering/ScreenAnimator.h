#ifndef SCREEN_ANIMATOR_H
#define SCREEN_ANIMATOR_H

// Ce qui fait vivre l'écran affiché sans message du hub (US-FW-016 CA-2) : appelé à la fin de chaque tour de `loop()` avec l'heure du tour, lue une seule fois (CA-1).
// Il ne redessine que ce qui a changé et n'attend jamais.
class ScreenAnimator
{
public:
    virtual ~ScreenAnimator() = default;
    virtual void Animate(unsigned long nowMilliseconds) = 0;
};

#endif
