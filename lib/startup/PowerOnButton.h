#ifndef POWER_ON_BUTTON_H
#define POWER_ON_BUTTON_H

#include "DebouncedButtonReader.h"
#include "GpioPinReader.h"
#include "Sleeper.h"

// Le bouton rouge tenu à l'allumage (US-FW-022 CA-10) : enfoncé à la lecture faite avant le Wi-Fi, et toujours enfoncé après la fenêtre d'anti-rebond (décision #203).
// Lu une seule fois, dans `setup()`, qui reste bloquant (US-FW-005 CA-11) : l'attente passe par `Sleeper`.
class PowerOnButton
{
private:
    GpioPinReader &pin;
    Sleeper &sleeper;

public:
    PowerOnButton(GpioPinReader &pin, Sleeper &sleeper) : pin(pin), sleeper(sleeper)
    {
    }

    // Relâché à la première lecture : faux, sans attendre.
    bool IsHeld()
    {
        if (!pin.Read())
            return false;
        sleeper.Sleep(ButtonDebounce::WindowMilliseconds);
        return pin.Read();
    }
};

#endif
