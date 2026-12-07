#ifndef SOUND_QUEUE_H
#define SOUND_QUEUE_H

#include <deque>
#include <string>
#include "SoundPlayer.h"
#include "SystemSounds.h"

class SoundQueue
{
private:
    SoundPlayer &soundPlayer;
    std::deque<std::string> waiting;
    std::string current;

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
        // L'ambiance en cours est coupée aussitôt par tout son qui arrive, sans reprise (US-FW-021 CA-4).
        if (soundPlayer.IsPlaying() && SystemSounds::IsAmbience(current))
            soundPlayer.Stop();
        Advance();
    }

    // Un tour de `loop()` : lance le son suivant quand le lecteur est libre. Ne bloque pas.
    void Advance()
    {
        if (soundPlayer.IsPlaying() || waiting.empty())
            return;
        current = waiting.front();
        soundPlayer.Play(current);
        waiting.pop_front();
    }
};

#endif
