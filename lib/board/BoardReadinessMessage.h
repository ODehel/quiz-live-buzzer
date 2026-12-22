#ifndef BOARD_READINESS_MESSAGE_H
#define BOARD_READINESS_MESSAGE_H

#include <string>
#include "BoardReadiness.h"
#include "BoardWakeUp.h"

// La ligne du port série qui dit l'issue de l'attente (décision #249), sans fin de ligne. Le smoke test la lit telle quelle : la changer, c'est le changer.
inline std::string BoardReadinessMessage(const BoardReadiness &readiness)
{
    if (readiness.IsReady())
        return "Board ready after " + std::to_string(readiness.elapsedMilliseconds) + " ms.";

    const auto stateOf = [](bool answers) { return answers ? "ok" : "missing"; };
    return "Board not ready after " + std::to_string(BoardWakeUp::TimeoutMilliseconds) + " ms: controller " + stateOf(readiness.controllerAnswers) + ", touch " + stateOf(readiness.touchAnswers) + ".";
}

#endif
