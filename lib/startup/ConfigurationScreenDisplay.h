#ifndef CONFIGURATION_SCREEN_DISPLAY_H
#define CONFIGURATION_SCREEN_DISPLAY_H

#include <string>
#include "Screen.h"
#include "ScreenPresenter.h"

// Montre D6, l'écran de configuration (US-FW-022 CA-1) : il remplace l'écran courant, quel qu'il soit, sous le bandeau de l'init, avec la chaîne du QR telle que reçue
// (en production, la chaîne `WIFI:` du point d'accès, CA-12). Local au démarrage : il ne voit ni le hub ni le mode du buzzer (CA-4). Code dormant : aucun code de `src/` ne l'appelle encore.
class ConfigurationScreenDisplay
{
private:
    Screen &screen;
    ScreenPresenter presenter;

public:
    ConfigurationScreenDisplay(Screen &screen) : screen(screen)
    {
    }

    void Show(const std::string &qrText)
    {
        screen.Display(presenter.TopBarForInit(), presenter.ScreenForConfiguration(qrText));
    }
};

#endif
