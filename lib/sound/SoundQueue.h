#ifndef SOUND_QUEUE_H
#define SOUND_QUEUE_H

#include <deque>
#include <string>
#include "SoundPlayer.h"

class SoundQueue
{
private:
    SoundPlayer &soundPlayer;
    std::deque<std::string> waiting;

public:
    explicit SoundQueue(SoundPlayer &soundPlayer) : soundPlayer(soundPlayer)
    {
    }

    void Enqueue(const std::string &soundId)
    {
        waiting.push_back(soundId);
        Advance();
    }

    // Un tour de `loop()` : lance le son suivant quand le lecteur est libre. Ne bloque pas.
    void Advance()
    {
        if (soundPlayer.IsPlaying() || waiting.empty())
            return;
        soundPlayer.Play(waiting.front());
        waiting.pop_front();
    }
};

#endif
