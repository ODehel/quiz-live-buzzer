#ifndef SOUND_TASK_H
#define SOUND_TASK_H

#include "SoundLoop.h"

// Fait tourner le son dans sa propre tâche FreeRTOS (US-FW-021 CA-10 ; décision #253) : `loop()` s'arrête pendant qu'il dessine un
// écran, plus longtemps que l'avance du haut-parleur. Les demandes de `loop()` passent par `SoundLoop`, qui les met à l'abri du tour.
class SoundTask
{
public:
    // Lance la tâche, pour toujours. Faux si elle n'a pas démarré : le buzzer reste muet, le jeu continue.
    bool Start(SoundLoop &soundLoop);
};

#endif
