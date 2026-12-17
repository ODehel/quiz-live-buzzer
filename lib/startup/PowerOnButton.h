#ifndef POWER_ON_BUTTON_H
#define POWER_ON_BUTTON_H

#include "GpioPinReader.h"
#include "Sleeper.h"

class PowerOnButton
{
private:
    GpioPinReader &pin;
    Sleeper &sleeper;

public:
    PowerOnButton(GpioPinReader &pin, Sleeper &sleeper) : pin(pin), sleeper(sleeper)
    {
    }

    bool IsHeld()
    {
        return pin.Read();
    }
};

#endif
