#include <Arduino.h>
#include <driver/gpio.h>
#include "ArduinoTouchInterruptLine.h"

ArduinoTouchInterruptLine::ArduinoTouchInterruptLine(int pin) : pin(pin)
{
}

void ArduinoTouchInterruptLine::HoldLow()
{
    // Le niveau avant le sens (Elecrow fait l'inverse) : la broche devient une sortie déjà basse, sans passer par un niveau haut resté dans le registre.
    // Par le pilote de l'ESP-IDF : avec Arduino 3.3.9, `digitalWrite` n'écrit rien tant que `pinMode` n'a pas pris la broche.
    gpio_set_level(static_cast<gpio_num_t>(pin), 0);
    pinMode(pin, OUTPUT);
}

void ArduinoTouchInterruptLine::Release()
{
    pinMode(pin, INPUT);
}
