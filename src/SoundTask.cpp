#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "SoundTask.h"

namespace
{
    // Pile de la tâche : celle de `loop()`, où ce tour tournait ; non mesurée.
    constexpr uint32_t SoundTaskStackBytes = 8192;
    // Au-dessus de `loop()` (1), bien au-dessous du Wi-Fi ; sur le cœur 0, loin du dessin et de l'interruption qui recopie l'image.
    constexpr UBaseType_t SoundTaskPriority = 2;
    constexpr BaseType_t SoundTaskCore = 0;
    // Un tour lit 512 octets au plus, soit 2,7 ms de son en stéréo à 48 kHz : il en faut un plus souvent que cela.
    constexpr TickType_t PauseBetweenTurns = pdMS_TO_TICKS(1);

    void RunSound(void *parameter)
    {
        SoundLoop &soundLoop = *static_cast<SoundLoop *>(parameter);
        while (true)
        {
            soundLoop.Tick();
            vTaskDelay(PauseBetweenTurns);
        }
    }
}

bool SoundTask::Start(SoundLoop &soundLoop)
{
    return xTaskCreatePinnedToCore(RunSound, "sound", SoundTaskStackBytes, &soundLoop, SoundTaskPriority, nullptr, SoundTaskCore) == pdPASS;
}
