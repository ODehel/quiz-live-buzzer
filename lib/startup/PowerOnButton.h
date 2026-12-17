#ifndef POWER_ON_BUTTON_H
#define POWER_ON_BUTTON_H

#include "DebouncedButtonReader.h"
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
        pin.Read();
        sleeper.Sleep(ButtonDebounce::WindowMilliseconds);
        return pin.Read();
    }
};

#endif
