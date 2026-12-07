#ifndef SOUND_QUEUE_H
#define SOUND_QUEUE_H

#include <string>
#include "SoundPlayer.h"

class SoundQueue
{
private:
    SoundPlayer &soundPlayer;

public:
    explicit SoundQueue(SoundPlayer &soundPlayer) : soundPlayer(soundPlayer)
    {
    }

    void Enqueue(const std::string &soundId)
    {
    }

    void Advance()
    {
    }
};

#endif
