#ifndef BOARD_WAKE_UP_H
#define BOARD_WAKE_UP_H

#include <algorithm>
#include <cstdint>
#include "BoardController.h"
#include "BoardReadiness.h"
#include "Clock.h"
#include "I2cDevice.h"
#include "Sleeper.h"
#include "TouchInterruptLine.h"

// Attend que le contrôleur de la CrowPanel Advance (0x30) et son tactile (0x5D) répondent, en les réveillant tant que l'un des deux manque (décision #249).
// Séquence d'Elecrow, V1.2 et V1.3, lesson-03 `BigInch_LVGL.ino` (commit 4c0866ff). Bloquant, comme tout `setup()` (US-FW-005 CA-11).
class BoardWakeUp
{
public:
    // Au-delà, le démarrage continue sans la carte : écran noir ou tactile muet plutôt qu'un buzzer bloqué (choix d'Olivier, décision #249).
    static constexpr unsigned long TimeoutMilliseconds = 5000;

    BoardWakeUp(I2cDevice &controllerDevice, I2cDevice &touchDevice, BoardController &controller, TouchInterruptLine &touchInterruptLine, Clock &clock, Sleeper &sleeper)
        : controllerDevice(controllerDevice), touchDevice(touchDevice), controller(controller), touchInterruptLine(touchInterruptLine), clock(clock), sleeper(sleeper)
    {
    }

    BoardReadiness WaitUntilReady()
    {
        const unsigned long begunAt = clock.NowMilliseconds();
        while (true)
        {
            const BoardReadiness readiness{controllerDevice.Answers(), touchDevice.Answers(), clock.NowMilliseconds() - begunAt};
            if (readiness.IsReady() || readiness.elapsedMilliseconds >= TimeoutMilliseconds)
                return readiness;
            WakeUp(begunAt);
        }
    }

private:
    // « 250 : Activate touch screen » (lesson-03).
    static constexpr uint8_t activateTouchCommand = 250;
    static constexpr unsigned long lineLowMilliseconds = 120;
    static constexpr unsigned long pauseMilliseconds = 100;

    I2cDevice &controllerDevice;
    I2cDevice &touchDevice;
    BoardController &controller;
    TouchInterruptLine &touchInterruptLine;
    Clock &clock;
    Sleeper &sleeper;

    // L'échec de la commande n'arrête rien : c'est la lecture suivante qui dit si la carte répond.
    void WakeUp(unsigned long begunAt)
    {
        controller.Send(activateTouchCommand);
        touchInterruptLine.HoldLow();
        SleepWithinTimeout(lineLowMilliseconds, begunAt);
        touchInterruptLine.Release();
        SleepWithinTimeout(pauseMilliseconds, begunAt);
    }

    // La dernière séquence est écourtée pour que la dernière lecture tombe à la fin du délai ; seul un bus bloqué (50 ms par envoi de `Wire`) peut la retarder.
    void SleepWithinTimeout(unsigned long milliseconds, unsigned long begunAt)
    {
        const unsigned long elapsed = clock.NowMilliseconds() - begunAt;
        if (elapsed < TimeoutMilliseconds)
            sleeper.Sleep(std::min(milliseconds, TimeoutMilliseconds - elapsed));
    }
};

#endif
