#ifndef BUTTON_PIN_H
#define BUTTON_PIN_H

// La broche du bouton rouge de chaque carte : `main.cpp` construit `ArduinoGpioPinReader` avec celle de la carte (`BOARD_CROWPANEL_ADVANCE`).
namespace ButtonPins
{
    // CrowPanel Basic 5.0 : le GPIO 38, libre sur cette carte.
    inline constexpr int Basic = 38;

    // CrowPanel Advance 5.0 : le GPIO 38 y est B4 du bus RGB et aucun GPIO libre n'est exposé ; le microrupteur va sur le GPIO 44, RX de l'UART0
    // (prise UART0-IN), contact vers la masse, tirage interne (`hardware/enclosure/CDC-boitier.md` §3.3). Le port série ne reçoit plus rien.
    inline constexpr int Advance = 44;
}

#endif
