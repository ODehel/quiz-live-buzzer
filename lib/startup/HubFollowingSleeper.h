#ifndef HUB_FOLLOWING_SLEEPER_H
#define HUB_FOLLOWING_SLEEPER_H

#include <algorithm>
#include <optional>
#include "HubAddress.h"
#include "HubLocation.h"
#include "HubSearch.h"
#include "Sleeper.h"

// L'attente entre deux essais du login de `setup()` (US-FW-023 CA-9) : le hub est cherché pendant qu'elle dure, sans la rallonger.
// Une réponse venue d'une autre adresse ou d'un autre port est adoptée et l'attente s'arrête, pour que l'essai suivant y aille aussitôt ;
// une réponse de l'adresse connue ne change rien. Le login bloque `setup()` assez longtemps pour que deux hubs qui répondent ne se disputent pas le buzzer sans fin.
class HubFollowingSleeper : public Sleeper
{
private:
    Sleeper &sleeper;
    HubSearch &hubSearch;
    HubLocation &hubLocation;

    static constexpr unsigned long SliceMilliseconds = 100;

    bool AdoptsAnotherHub()
    {
        const std::optional<HubAddress> hub = hubSearch.Poll();
        if (!hub || !hubLocation.IsElsewhere(*hub))
            return false;
        hubLocation.Set(*hub);
        return true;
    }

public:
    HubFollowingSleeper(Sleeper &sleeper, HubSearch &hubSearch, HubLocation &hubLocation)
        : sleeper(sleeper), hubSearch(hubSearch), hubLocation(hubLocation)
    {
    }

    void Sleep(unsigned long milliseconds) override
    {
        while (milliseconds > 0)
        {
            const unsigned long slice = std::min(milliseconds, +SliceMilliseconds);
            sleeper.Sleep(slice);
            milliseconds -= slice;
            if (AdoptsAnotherHub())
                break;
        }
        hubSearch.Stop();
    }
};

#endif
