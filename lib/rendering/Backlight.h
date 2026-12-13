#ifndef BACKLIGHT_H
#define BACKLIGHT_H

#include <cstdint>
#include "BoardController.h"

// Le rétro-éclairage de la CrowPanel Advance 5.0, cartes V1.2 et V1.3 (décision #198) : il s'allume par une commande au
// contrôleur de la carte. Non câblé : rien ne le construit.
class Backlight
{
public:
    explicit Backlight(BoardController &controller) : controller(controller) {}

    // Allume le rétro-éclairage au plus fort et rend vrai si le contrôleur a reçu la commande ; faux sinon, sans réessai.
    bool SwitchOn()
    {
        controller.Send(brightestCommand);
        return false;
    }

private:
    // « 0 is the brightest backlight » : exemple Elecrow V1.2 et V1.3, lesson-03 `BigInch_LVGL.ino` (0 à 245, 245 l'éteint).
    static constexpr uint8_t brightestCommand = 0;

    BoardController &controller;
};

#endif
