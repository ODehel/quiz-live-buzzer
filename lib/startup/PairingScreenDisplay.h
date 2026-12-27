#ifndef PAIRING_SCREEN_DISPLAY_H
#define PAIRING_SCREEN_DISPLAY_H

#include <string>
#include "Screen.h"
#include "ScreenPresenter.h"

// Montre l'écran d'appairage (US-FW-024 CA-8) : il remplace l'écran d'init, sous le même bandeau, avec le nom que le buzzer annonce en Bluetooth, lu à l'affichage.
// Local au démarrage : il ne voit ni le hub ni le mode du buzzer.
class PairingScreenDisplay
{
private:
    Screen &screen;
    const std::string &buzzerName;
    ScreenPresenter presenter;

public:
    PairingScreenDisplay(Screen &screen, const std::string &buzzerName) : screen(screen), buzzerName(buzzerName)
    {
    }

    void Show()
    {
        screen.Display(presenter.TopBarForInit(), presenter.ScreenForPairing(buzzerName));
    }
};

#endif
