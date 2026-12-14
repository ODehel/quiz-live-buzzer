#include <Wire.h>
#include "WireBoardController.h"

namespace
{
    // Exemples Elecrow V1.2 et V1.3 (lesson-02 `OnlineAudio_large.ino`, lesson-10 `Mic_Record_5s_Playback.ino`, dépôt
    // Elecrow-RD/CrowPanel-Advance-5-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480 au commit a4aed2f) : contrôleur à 0x30.
    // Les broches du bus viennent du constructeur (`TouchPanelProfiles::Advance`, source unique).
    constexpr uint8_t Address = 0x30;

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
