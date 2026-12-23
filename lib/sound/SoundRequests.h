#ifndef SOUND_REQUESTS_H
#define SOUND_REQUESTS_H

#include <string>

// Ce que les messages du hub et la liaison demandent au son (US-FW-021 CA-1, CA-5, CA-6, CA-7), tel que `HubMessageDispatcher` l'appelle.
class SoundRequests
{
public:
    virtual ~SoundRequests() = default;

    virtual void Enqueue(const std::string &soundId) = 0;
    virtual void EnqueueUrl(const std::string &url) = 0;
    virtual void OnEliminated() = 0;
    virtual void OnLinkLost() = 0;
};

#endif
