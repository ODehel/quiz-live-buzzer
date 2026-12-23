#ifndef SOUND_QUEUE_H
#define SOUND_QUEUE_H

#include <cstddef>
#include <deque>
#include <string>
#include "SoundPlayer.h"
#include "SoundRequests.h"
#include "SystemSounds.h"

class SoundQueue : public SoundRequests
{
private:
    // Un son de la file : un son système désigné par son `sound_id`, ou un son distant désigné par son `url` (son d'une question, US-FW-021 CA-7).
    struct QueuedSound
    {
        enum class Source
        {
            System,
            Url
        };

        Source source;
        std::string value;
    };

    SoundPlayer &soundPlayer;
    std::deque<QueuedSound> waiting;
    QueuedSound current{QueuedSound::Source::System, ""};
    bool isEliminated = false;

    // US-FW-021 CA-3 : quatre sons en attente au plus, sans compter celui en cours.
    static constexpr size_t maxWaiting = 4;

    // Seul un son système peut être l'ambiance : une `url` ne l'est jamais, quel que soit son texte (US-FW-021 CA-4).
    static bool IsAmbience(const QueuedSound &sound)
    {
        return MayBeAmbience(sound.source) && SystemSounds::IsAmbience(sound.value);
    }

    static bool MayBeAmbience(QueuedSound::Source source)
    {
        switch (source)
        {
        case QueuedSound::Source::System:
            return true;
        case QueuedSound::Source::Url:
            return false;
        }
        return false;
    }

    // Un son préchargé se termine à la perte de liaison ; un son lu en flux est coupé (US-FW-021 CA-6).
    static bool IsStreamed(QueuedSound::Source source)
    {
        switch (source)
        {
        case QueuedSound::Source::System:
            return false;
        case QueuedSound::Source::Url:
            return true;
        }
        return false;
    }

    bool IsAmbiencePlaying() const
    {
        return soundPlayer.IsPlaying() && IsAmbience(current);
    }

    bool Start(const QueuedSound &sound)
    {
        switch (sound.source)
        {
        case QueuedSound::Source::System:
            return soundPlayer.Play(sound.value);
        case QueuedSound::Source::Url:
            return soundPlayer.PlayUrl(sound.value);
        }
        return false;
    }

    void Push(const QueuedSound &sound)
    {
        if (isEliminated)
            return;
        if (waiting.size() == maxWaiting)
            waiting.pop_front();
        waiting.push_back(sound);
        // L'ambiance en cours est coupée aussitôt par tout son qui arrive, sans reprise (US-FW-021 CA-4).
        if (IsAmbiencePlaying())
            soundPlayer.Stop();
        Advance();
    }

public:
    explicit SoundQueue(SoundPlayer &soundPlayer) : soundPlayer(soundPlayer)
    {
    }

    void Enqueue(const std::string &soundId) override
    {
        Push({QueuedSound::Source::System, soundId});
    }

    // Le son d'une question suit la même file que les sons système (US-FW-021 CA-3, CA-7).
    void EnqueueUrl(const std::string &url) override
    {
        Push({QueuedSound::Source::Url, url});
    }

    // Un tour de `loop()` : lance le son suivant quand le lecteur est libre. Ne bloque pas.
    // Un son qui ne démarre pas est abandonné, sans relance : la file passe au suivant (US-FW-021 CA-8).
    // Une ambiance arrivée à son tour avec un autre son derrière elle est sautée, jamais jouée (US-FW-021 CA-4).
    void Advance()
    {
        if (soundPlayer.IsPlaying())
            return;
        while (!waiting.empty())
        {
            current = waiting.front();
            waiting.pop_front();
            if (IsAmbience(current) && !waiting.empty())
                continue;
            if (Start(current))
                return;
        }
    }

    // Silence total une fois Éliminé : le son en cours est coupé, la file vidée, plus rien n'est joué (US-FW-021 CA-5).
    void OnEliminated() override
    {
        isEliminated = true;
        soundPlayer.Stop();
        waiting.clear();
    }

    // La file est vidée (un son d'événement passé est périmé) ; le son préchargé en cours se termine, le son d'une question, lu en flux, est coupé (US-FW-021 CA-6).
    void OnLinkLost() override
    {
        waiting.clear();
        if (IsStreamed(current.source))
            soundPlayer.Stop();
    }
};

#endif
