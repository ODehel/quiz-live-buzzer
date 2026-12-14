#ifndef BUZZER_LOOP_H
#define BUZZER_LOOP_H

#include "ButtonPressDetector.h"
#include "Clock.h"
#include "NetworkHalt.h"
#include "NetworkLoop.h"
#include "ScreenAnimator.h"
#include "StartupSequence.h"

// Un tour de `loop()` : l'heure lue une seule fois, le réseau, les deux lectures d'appui (bouton physique, tactile), puis l'animateur de l'écran avec l'heure du tour
// (US-FW-016 CA-1, CA-2). Rien du tout quand le
// démarrage est arrêté par un login refusé (US-FW-005 CA-5) ou quand le réseau est arrêté (élimination, `401` en reconnexion).
class BuzzerLoop
{
private:
    const StartupSequence &startupSequence;
    const NetworkHalt &networkHalt;
    NetworkLoop &networkLoop;
    ButtonPressDetector &buttonPressDetector;
    ButtonPressDetector &touchPressDetector;
    Clock &clock;
    ScreenAnimator &screenAnimator;

public:
    BuzzerLoop(const StartupSequence &startupSequence, const NetworkHalt &networkHalt, NetworkLoop &networkLoop, ButtonPressDetector &buttonPressDetector, ButtonPressDetector &touchPressDetector,
               Clock &clock, ScreenAnimator &screenAnimator)
        : startupSequence(startupSequence), networkHalt(networkHalt), networkLoop(networkLoop), buttonPressDetector(buttonPressDetector), touchPressDetector(touchPressDetector),
          clock(clock), screenAnimator(screenAnimator)
    {
    }

    void Tick()
    {
        if (startupSequence.IsHalted() || networkHalt.IsHalted())
            return;
        const unsigned long now = clock.NowMilliseconds();
        networkLoop.Loop();
        buttonPressDetector.Poll();
        touchPressDetector.Poll();
        screenAnimator.Animate(now);
    }
};

#endif
