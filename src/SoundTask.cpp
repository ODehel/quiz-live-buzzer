#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "SoundTask.h"

namespace
{
    // Pile de la tâche : celle de `loop()`, où ce tour tournait ; non mesurée.
    constexpr uint32_t SoundTaskStackBytes = 8192;
    // Au-dessus de `loop()` (1) : le son interrompt le dessin d'un écran. Sur le même cœur que `loop()`,
    // le seul placement mesuré avec les bibliothèques recompilées (programme d'essai, décision #253) : aucune image décalée, aucun trou.
    constexpr UBaseType_t SoundTaskPriority = 2;
    constexpr BaseType_t SoundTaskCore = 1;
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
