#ifndef SOUND_QUEUE_H
#define SOUND_QUEUE_H

#include <cstddef>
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
    bool isEliminated = false;

    // US-FW-021 CA-3 : quatre sons en attente au plus, sans compter celui en cours.
    static constexpr size_t maxWaiting = 4;

    bool IsAmbiencePlaying() const
    {
        return soundPlayer.IsPlaying() && SystemSounds::IsAmbience(current);
    }

public:
    explicit SoundQueue(SoundPlayer &soundPlayer) : soundPlayer(soundPlayer)
    {
    }

    void Enqueue(const std::string &soundId)
    {
        if (isEliminated)
            return;
        if (waiting.size() == maxWaiting)
            waiting.pop_front();
        waiting.push_back(soundId);
        // L'ambiance en cours est coupée aussitôt par tout son qui arrive, sans reprise (US-FW-021 CA-4).
        if (IsAmbiencePlaying())
            soundPlayer.Stop();
        Advance();
    }

    void EnqueueUrl(const std::string &url)
    {
        soundPlayer.PlayUrl(url);
    }

    // Un tour de `loop()` : lance le son suivant quand le lecteur est libre. Ne bloque pas.
    // Un son qui ne démarre pas est abandonné, sans relance : la file passe au suivant (US-FW-021 CA-8).
    void Advance()
    {
        if (soundPlayer.IsPlaying())
            return;
        while (!waiting.empty())
        {
            current = waiting.front();
            waiting.pop_front();
            if (soundPlayer.Play(current))
                return;
        }
    }

    // Silence total une fois Éliminé : le son en cours est coupé, la file vidée, plus rien n'est joué (US-FW-021 CA-5).
    void OnEliminated()
    {
        isEliminated = true;
        soundPlayer.Stop();
        waiting.clear();
    }

    // La file est vidée (un son d'événement passé est périmé) ; le son préchargé en cours se termine (US-FW-021 CA-6).
    void OnLinkLost()
    {
        waiting.clear();
    }
};

#endif
