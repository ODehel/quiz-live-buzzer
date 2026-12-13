#ifndef SPEAKER_AMPLIFIER_H
#define SPEAKER_AMPLIFIER_H

#include <cstdint>
#include "BoardController.h"

class SpeakerAmplifier
{
public:
    explicit SpeakerAmplifier(BoardController &controller) : controller(controller) {}

    bool SwitchOn()
    {
        return controller.Send(248);
    }

private:
    BoardController &controller;
};

#endif
