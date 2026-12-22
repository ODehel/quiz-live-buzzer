// Essai jetable du bounce buffer sur la CrowPanel Advance (décision #250) : le réglage `bounce16`, les mêmes passages que la sonde directe (`tools/shift-probe/`), par le pilote RGB de
// l'ESP-IDF 5.5 (Arduino 3.3.9). Projet PlatformIO à part : voir `README.md`. Contrat du port série : `tools/shift-probe/README.md`.
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include "BouncePanel.h"
#include "GfxScreen.h"
#include "TouchPanelProfile.h" // lu par `ShiftPassages.h` : PlatformIO ne lie `lib/input` que si un fichier compilé le nomme lui-même
#include "../shift-probe/ShiftPassages.h"

using namespace ShiftProbe;

namespace
{
    BouncePanel panel;
    lgfx::LGFX_Device lcd;
}

// Toute la mesure tient dans `setup()`. Il tourne sur le cœur 1, comme le dessin : le pilote y installe l'interruption qui recopie les lignes, loin du Wi-Fi (cœur 0).
void setup()
{
    ProbeDevice::BeginProbe();
    SwitchBoardOn();
    ProbeDevice::PrintLine(StartLine(Bounce16));
    lcd.setPanel(&panel);
    if (!lcd.init())
    {
        // Sans dalle, aucun écran à dessiner : les deux lignes seules.
        ProbeDevice::PrintLine(PanelErrorLine());
        ProbeDevice::PrintLine(DoneLine());
        return;
    }
    if (MeasureSetting(lcd, Bounce16))
        FinishMeasure(lcd);
}

void loop()
{
    delay(1000);
}
