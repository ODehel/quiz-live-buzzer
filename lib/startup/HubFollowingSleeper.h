#ifndef HUB_FOLLOWING_SLEEPER_H
#define HUB_FOLLOWING_SLEEPER_H

#include "HubLocation.h"
#include "HubSearch.h"
#include "Sleeper.h"

class HubFollowingSleeper : public Sleeper
{
private:
    Sleeper &sleeper;

public:
    HubFollowingSleeper(Sleeper &sleeper, HubSearch &, HubLocation &) : sleeper(sleeper)
    {
    }

    void Sleep(unsigned long milliseconds) override
    {
        sleeper.Sleep(milliseconds);
    }
};

#endif
