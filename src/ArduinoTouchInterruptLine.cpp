#include <Arduino.h>
#include "ArduinoTouchInterruptLine.h"

ArduinoTouchInterruptLine::ArduinoTouchInterruptLine(int pin) : pin(pin)
{
}

void ArduinoTouchInterruptLine::HoldLow()
{
    // Le niveau avant le sens (Elecrow fait l'inverse) : la broche devient une sortie déjà basse, sans passer par un niveau haut resté dans le registre.
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
}

void ArduinoTouchInterruptLine::Release()
{
    pinMode(pin, INPUT);
}
