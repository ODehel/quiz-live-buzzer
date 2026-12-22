#include <Wire.h>
#include "WireI2cDevice.h"

namespace
{
    // `endTransmission` rend 0 quand la puce a acquitté son adresse (transmission vide, comme `i2cScanForAddress` d'Elecrow, lesson-03).
    constexpr uint8_t Acknowledged = 0;
}

WireI2cDevice::WireI2cDevice(uint8_t address) : address(address)
{
}

bool WireI2cDevice::Answers()
{
    Wire.beginTransmission(address);
    return Wire.endTransmission() == Acknowledged;
}
