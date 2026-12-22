#ifndef SHIFT_PROBE_SHIFT_PASSAGES_H
#define SHIFT_PROBE_SHIFT_PASSAGES_H

#include <Arduino.h>
#include <optional>
#include <string>
#include "ArduinoTouchInterruptLine.h"
#include "Backlight.h"
#include "BoardReadinessMessage.h"
#include "BoardWakeUp.h"
#include "GfxScreen.h"
#include "ShiftPlan.h"
#include "TouchPanelProfile.h"
#include "WireBoardController.h"
#include "WireI2cDevice.h"
#include "../probe-common/ProbeDevice.h"

// Le code de la carte commun à la sonde directe (`DirectProbe.cpp`) et à l'essai du tampon rapide (`tools/bounce-trial/`) : l'allumage de la CrowPanel Advance et les passages d'un réglage.
// Ni l'un ni l'autre ne choisit la dalle ici : `lcd` est donné par le programme.
namespace ShiftProbe
{
    inline const std::string Banner = "BANDEAU FIXE · SONDE DU DÉCALAGE";
    inline const std::string ReflashNote = "Débrancher, puis reflasher le firmware normal (env esp32-advance)";

    // Allume la carte comme `src/main.cpp` : le bus I²C, l'attente du contrôleur (0x30) et du tactile (5 s au plus), le rétro-éclairage. Une puce muette n'arrête pas la mesure.
    inline void SwitchBoardOn()
    {
        constexpr int touchInterruptPin = 1; // la ligne INT du GT911, comme dans `src/main.cpp`
        WireBoardController boardController{TouchPanelProfiles::Advance.sdaPin, TouchPanelProfiles::Advance.sclPin};
        WireI2cDevice controllerDevice{WireBoardController::Address};
        WireI2cDevice touchDevice{TouchPanelProfiles::Advance.i2cAddress};
        ArduinoTouchInterruptLine touchInterruptLine{touchInterruptPin};
        BoardWakeUp boardWakeUp{controllerDevice, touchDevice, boardController, touchInterruptLine, ProbeDevice::arduinoClock, ProbeDevice::arduinoSleeper};
        Backlight backlight{boardController};

        boardController.Begin();
        Serial.println(BoardReadinessMessage(boardWakeUp.WaitUntilReady()).c_str());
        if (!backlight.SwitchOn())
            Serial.println("Board controller (0x30) did not answer: the backlight stays off.");
    }

    // S0 : l'écran réel d'une question, dessiné une fois avant `BEGIN` ; plus aucun dessin ni aucune ligne pendant 10 s.
    inline void PlayStillImage(GfxScreen &gfxScreen, const Setting &setting, Stage stage)
    {
        gfxScreen.Display(ProbeDevice::GameTopBar, ZonesScreen{ProbeDevice::Choices, Header(Scenario::StillImage, setting, stage), std::nullopt});
        ProbeDevice::BeginScenario(Scenario::StillImage, stage);
        delay(ScenarioMilliseconds);
        ProbeDevice::PrintLine(StillImageEndLine(stage, ProbeDevice::receivedBytes.load(std::memory_order_relaxed)));
    }

    // Un passage après sa pause. Un `GfxScreen` neuf à chaque fois : il retient la police chargée dans la dalle, que l'écran de pause vient de changer sans lui.
    inline void PlayAfterPause(lgfx::LGFX_Device &lcd, const Setting &setting, const Passage &passage)
    {
        ProbeDevice::DrawBackdrop(lcd, Banner, std::string("Pause · ") + setting.name + " · " + StageTitle(passage.stage), std::string("Prochain : ") + Title(passage.scenario),
                                  "Réponds dans le script, il relance la mesure");
        ProbeDevice::WaitForByte(WaitLine(passage.scenario, passage.stage));
        GfxScreen gfxScreen{lcd};
        switch (passage.scenario)
        {
        case Scenario::StillImage:
            PlayStillImage(gfxScreen, setting, passage.stage);
            return;
        case Scenario::CountdownAndBlink:
            ProbeDevice::PlayCountdownAndBlink(gfxScreen, passage.scenario, passage.stage, Header(passage.scenario, setting, passage.stage));
            return;
        }
    }

    // Rejoint le Wi-Fi, puis joue les quatre passages du réglage. Faux si le Wi-Fi n'est pas rejoint : la mesure est alors finie (`PROBE DONE` écrite).
    inline bool MeasureSetting(lgfx::LGFX_Device &lcd, const Setting &setting)
    {
        const std::optional<WifiFailure> failure = ProbeDevice::JoinWifiAndListen(lcd, Banner);
        if (failure)
        {
            ProbeDevice::PrintLine(WifiErrorLine(*failure));
            ProbeDevice::FinishProbe(lcd, Banner, "Wi-Fi non rejoint", ReflashNote);
            return false;
        }
        for (const Passage &passage : Passages)
            PlayAfterPause(lcd, setting, passage);
        return true;
    }

    // Le dernier passage du dernier réglage du programme est joué.
    inline void FinishMeasure(lgfx::LGFX_Device &lcd)
    {
        ProbeDevice::FinishProbe(lcd, Banner, "Tous les passages sont mesurés", ReflashNote);
    }
}

#endif
