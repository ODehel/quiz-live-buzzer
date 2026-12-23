#ifndef SOUND_LOOP_H
#define SOUND_LOOP_H

#include "AmplifiedSoundPlayer.h"
#include "SoundQueue.h"
#include "StreamingSoundPlayer.h"

class SoundLoop
{
public:
    SoundLoop(StreamingSoundPlayer &, SoundQueue &, AmplifiedSoundPlayer &)
    {
    }

    void Tick()
    {
    }
};

#endif
