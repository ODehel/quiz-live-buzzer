#ifndef BUZZER_LOOP_H
#define BUZZER_LOOP_H

#include "ButtonPressDetector.h"
#include "Clock.h"
#include "NetworkHalt.h"
#include "NetworkLoop.h"
#include "PairingPoller.h"
#include "ScreenAnimator.h"
#include "StartupSequence.h"

// Un tour de `loop()` : l'appairage d'abord (US-FW-024 CA-11), puis l'heure lue une seule fois, le réseau, les deux lectures d'appui (bouton physique, tactile), puis l'animateur de l'écran avec l'heure du tour
// (US-FW-016 CA-1, CA-2). L'appairage seul quand le démarrage est arrêté par un login refusé (US-FW-005 CA-5) ou quand le réseau est arrêté (`401` ou `400` en reconnexion).
class BuzzerLoop
{
private:
    PairingPoller &pairingPoller;
    const StartupSequence &startupSequence;
    const NetworkHalt &networkHalt;
    NetworkLoop &networkLoop;
    ButtonPressDetector &buttonPressDetector;
    ButtonPressDetector &touchPressDetector;
    Clock &clock;
    ScreenAnimator &screenAnimator;

public:
    BuzzerLoop(PairingPoller &pairingPoller, const StartupSequence &startupSequence, const NetworkHalt &networkHalt, NetworkLoop &networkLoop, ButtonPressDetector &buttonPressDetector, ButtonPressDetector &touchPressDetector,
               Clock &clock, ScreenAnimator &screenAnimator)
        : pairingPoller(pairingPoller), startupSequence(startupSequence), networkHalt(networkHalt), networkLoop(networkLoop), buttonPressDetector(buttonPressDetector), touchPressDetector(touchPressDetector),
          clock(clock), screenAnimator(screenAnimator)
    {
    }

    void Tick()
    {
        pairingPoller.Poll();
        if (IsHalted())
            return;
        const unsigned long now = clock.NowMilliseconds();
        networkLoop.Loop();
        buttonPressDetector.Poll();
        touchPressDetector.Poll();
        // Le réseau a pu s'arrêter pendant ce tour (`401` ou `400` en reconnexion) : l'écran qu'il vient de dessiner n'est plus animé (US-FW-016 CA-6).
        if (!IsHalted())
            screenAnimator.Animate(now);
    }

private:
    bool IsHalted() const
    {
        return startupSequence.IsHalted() || networkHalt.IsHalted();
    }
};

#endif
