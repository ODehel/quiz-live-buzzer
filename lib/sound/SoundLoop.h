#ifndef SOUND_LOOP_H
#define SOUND_LOOP_H

#include <mutex>
#include <string>
#include "AmplifiedSoundPlayer.h"
#include "SoundQueue.h"
#include "SoundRequests.h"
#include "StreamingSoundPlayer.h"

// Le tour du son (US-FW-021 CA-10) : le son en cours avance et nourrit le haut-parleur, la file voit sa fin et lance le suivant,
// puis l'ampli est coupé s'il ne joue plus rien. Il tourne sans arrêt, réseau arrêté compris (`BuzzerLoop` ne fait alors plus
// rien) : après une élimination, c'est lui qui coupe l'ampli (CA-5, CA-13).
// Il tourne dans sa propre tâche (`SoundTask`) et les demandes viennent de `loop()` : tout ce qui touche au son passe par lui, un
// appel à la fois.
class SoundLoop : public SoundRequests
{
private:
    StreamingSoundPlayer &player;
    SoundQueue &queue;
    AmplifiedSoundPlayer &amplifiedPlayer;
    std::mutex turn;

public:
    SoundLoop(StreamingSoundPlayer &player, SoundQueue &queue, AmplifiedSoundPlayer &amplifiedPlayer)
        : player(player), queue(queue), amplifiedPlayer(amplifiedPlayer)
    {
    }

    void Tick()
    {
        const std::lock_guard<std::mutex> lock{turn};
        player.Advance();
        queue.Advance();
        amplifiedPlayer.Advance();
    }

    void Enqueue(const std::string &soundId) override
    {
        const std::lock_guard<std::mutex> lock{turn};
        queue.Enqueue(soundId);
    }

    void EnqueueUrl(const std::string &url) override
    {
        const std::lock_guard<std::mutex> lock{turn};
        queue.EnqueueUrl(url);
    }

    void OnEliminated() override
    {
        const std::lock_guard<std::mutex> lock{turn};
        queue.OnEliminated();
    }

    void OnLinkLost() override
    {
        const std::lock_guard<std::mutex> lock{turn};
        queue.OnLinkLost();
    }
};

#endif
