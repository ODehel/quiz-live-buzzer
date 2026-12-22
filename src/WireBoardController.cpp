#include <Wire.h>
#include "WireBoardController.h"

namespace
{
    // `endTransmission` rend 0 quand le contrôleur a acquitté l'adresse et l'octet.
    constexpr uint8_t Acknowledged = 0;
}

WireBoardController::WireBoardController(int sdaPin, int sclPin)
    : sdaPin(sdaPin), sclPin(sclPin)
{
}

void WireBoardController::Begin()
{
    Wire.begin(sdaPin, sclPin);
}

bool WireBoardController::Send(uint8_t command)
{
    Wire.beginTransmission(Address);
    Wire.write(command);
    return Wire.endTransmission() == Acknowledged;
}
