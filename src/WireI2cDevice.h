#ifndef WIRE_I2C_DEVICE_H
#define WIRE_I2C_DEVICE_H

#include <cstdint>
#include "I2cDevice.h"

// Une puce du bus I²C déjà ouvert sur `Wire`, interrogée à son adresse. Câblé par `main.cpp` pour l'env `esp32-advance` seulement (décision #249).
class WireI2cDevice : public I2cDevice
{
public:
    explicit WireI2cDevice(uint8_t address);

    bool Answers() override;

private:
    const uint8_t address;
};

#endif
