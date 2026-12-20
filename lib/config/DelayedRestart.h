#ifndef DELAYED_RESTART_H
#define DELAYED_RESTART_H

#include <optional>
#include "Clock.h"
#include "Restarter.h"

// Le redémarrage 2 s après un enregistrement, le temps que la réponse parte : la page (US-FW-022 CA-16) et le Bluetooth (US-FW-024 CA-4, CA-7).
class DelayedRestart
{
private:
    Clock &clock;
    Restarter &restarter;
    // Le moment de l'enregistrement ; sans valeur tant que rien n'est enregistré.
    std::optional<unsigned long> savedAt;

    // Confirmé par Olivier, non mesuré (US-FW-022 constat 4).
    static constexpr unsigned long DelayMilliseconds = 2000;

public:
    DelayedRestart(Clock &clock, Restarter &restarter) : clock(clock), restarter(restarter)
    {
    }

    // Un nouvel enregistrement repousse le redémarrage : le délai repart de maintenant.
    void Schedule()
    {
        savedAt = clock.NowMilliseconds();
    }

    // Appelé à chaque tour de boucle : redémarre le buzzer quand le délai après le dernier enregistrement est écoulé.
    void Poll()
    {
        if (savedAt && clock.NowMilliseconds() - *savedAt >= DelayMilliseconds)
            restarter.Restart();
    }
};

#endif
