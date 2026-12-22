#ifndef ARDUINO_TOUCH_INTERRUPT_LINE_H
#define ARDUINO_TOUCH_INTERRUPT_LINE_H

#include "TouchInterruptLine.h"

// La ligne INT du tactile sur un GPIO, jamais pilotée haute. Câblé par `main.cpp` pour l'env `esp32-advance` seulement (décision #249).
class ArduinoTouchInterruptLine : public TouchInterruptLine
{
private:
    const int pin;

public:
    explicit ArduinoTouchInterruptLine(int pin);

    void HoldLow() override;
    void Release() override;
};

#endif
