#ifndef BOARD_READINESS_H
#define BOARD_READINESS_H

// Ce que l'attente du démarrage (`BoardWakeUp`, décision #249) a constaté à sa dernière lecture du bus.
struct BoardReadiness
{
    bool controllerAnswers;
    bool touchAnswers;
    unsigned long elapsedMilliseconds; // depuis le début de l'attente

    // La carte est prête quand les deux puces répondent à la même lecture.
    bool IsReady() const
    {
        return controllerAnswers && touchAnswers;
    }
};

#endif
