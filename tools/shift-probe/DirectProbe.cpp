// Sonde jetable du décalage de l'image sur la CrowPanel Advance (décision #250), compilée par l'env `esp32-advance-shift-probe` seulement, à la place de `src/main.cpp`.
// Deux réglages de LovyanGFX, le pilote du jeu (Arduino 2.0.17) : `direct16`, le réglage actuel, puis `direct12`, le même ralenti. Contrat du port série : `README.md`.
// LovyanGFX 1.3.0 ne sait pas relancer sa dalle à une autre fréquence : la sonde se redémarre entre les deux.
#include <Arduino.h>
#include <esp_system.h>
#include "Lgfx.h"
#include "GfxScreen.h"
#include "TouchPanelProfile.h" // lu par `ShiftPassages.h` : PlatformIO ne lie `lib/input` que si un fichier compilé le nomme lui-même
#include "ShiftPassages.h"

using namespace ShiftProbe;

namespace
{
    LGFX lcd;

    // La configuration du bus de `src/Lgfx.h`, relue puis rendue avec la seule fréquence changée : `Bus_RGB::config` ne fait que la copier, `lcd.init()` la lit.
    void SetPixelFrequency(uint32_t frequencyHz)
    {
        auto configuration = lcd._bus_instance.config();
        configuration.freq_write = frequencyHz;
        lcd._bus_instance.config(configuration);
    }
}

// Toute la mesure tient dans `setup()`.
void setup()
{
    ProbeDevice::BeginProbe();
    // Le seul redémarrage logiciel de ce programme est le sien, plus bas : la cause du démarrage suffit, sans drapeau en mémoire. Une mise sous tension, RST ou DTR/RTS
    // passent par la broche de reset de la puce (`ESP_RST_POWERON`), une panne donne `ESP_RST_PANIC` ou un chien de garde.
    const bool restartedByItself = esp_reset_reason() == ESP_RST_SW;
    const Setting &setting = DirectSettingAtBoot(restartedByItself);

    SwitchBoardOn();
    ProbeDevice::PrintLine(StartLine(setting));
    SetPixelFrequency(setting.pixelFrequencyHz);
    lcd.init();
    if (!MeasureSetting(lcd, setting))
        return;
    if (!restartedByItself)
    {
        Serial.flush(); // la dernière ligne `PROBE END` part avant le redémarrage
        ESP.restart();
    }
    FinishMeasure(lcd);
}

void loop()
{
    delay(1000);
}
