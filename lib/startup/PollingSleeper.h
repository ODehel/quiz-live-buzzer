#ifndef POLLING_SLEEPER_H
#define POLLING_SLEEPER_H

#include <algorithm>
#include "PairingPoller.h"
#include "Sleeper.h"

// L'attente de `setup()` (Wi-Fi, recherche du hub, login) coupée en tranches, l'appairage servi après chacune (US-FW-024 CA-11) : une écriture Bluetooth
// reçue entre deux tentatives de login n'attend pas la suivante.
class PollingSleeper : public Sleeper
{
private:
    Sleeper &sleeper;
    PairingPoller &pairingPoller;

    static constexpr unsigned long SliceMilliseconds = 100;

public:
    PollingSleeper(Sleeper &sleeper, PairingPoller &pairingPoller) : sleeper(sleeper), pairingPoller(pairingPoller)
    {
    }

    void Sleep(unsigned long milliseconds) override
    {
        while (milliseconds > 0)
        {
            const unsigned long slice = std::min(milliseconds, +SliceMilliseconds);
            sleeper.Sleep(slice);
            pairingPoller.Poll();
            milliseconds -= slice;
        }
    }
};

#endif
