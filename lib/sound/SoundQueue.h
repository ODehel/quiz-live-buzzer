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

    // US-FW-021 CA-3 : quatre sons en attente au plus, sans compter celui en cours.
    static constexpr size_t maxWaiting = 4;

public:
    explicit SoundQueue(SoundPlayer &soundPlayer) : soundPlayer(soundPlayer)
    {
    }

    void Enqueue(const std::string &soundId)
    {
        if (waiting.size() == maxWaiting)
            waiting.pop_front();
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
