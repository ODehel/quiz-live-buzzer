#ifndef ARDUINO_RANDOM_SOURCE_H
#define ARDUINO_RANDOM_SOURCE_H

#include <Arduino.h>
#include "RandomSource.h"

// Le générateur matériel de l'ESP32 : `random` le lit tant que `randomSeed` n'est pas appelé (US-FW-014 CA-3).
class ArduinoRandomSource : public RandomSource
{
public:
    size_t Below(size_t count) override
    {
        return static_cast<size_t>(random(static_cast<long>(count)));
    }
};

#endif
