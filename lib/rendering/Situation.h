#ifndef SITUATION_H
#define SITUATION_H

// Ce qui vient d'arriver au joueur et que son personnage joue (US-FW-014 CA-1, CA-2, CA-4) : le résultat d'une question, ou son élimination pour la question (`buzz_invalidated`).
enum class Situation
{
    RightAnswer,
    WrongAnswer,
    NoAnswer,
    Eliminated
};

#endif
