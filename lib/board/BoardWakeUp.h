#ifndef BOARD_WAKE_UP_H
#define BOARD_WAKE_UP_H

#include "BoardReadiness.h"
#include "I2cDevice.h"

class BoardWakeUp
{
public:
    BoardWakeUp(I2cDevice &, I2cDevice &) {}

    BoardReadiness WaitUntilReady()
    {
        return {true, true, 0};
    }
};

#endif
