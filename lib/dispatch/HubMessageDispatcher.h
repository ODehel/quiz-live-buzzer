#ifndef HUB_MESSAGE_DISPATCHER_H
#define HUB_MESSAGE_DISPATCHER_H

#include <string>
#include "BuzzerBehavior.h"
#include "HubMessage.h"
#include "SoundRequests.h"

class HubMessageDispatcher
{
private:
    BuzzerBehavior &buzzerBehavior;
    // Sans son, ni `play_system_sound`, ni `play_sound_url`, ni le son d'un `question_media` n'ont d'effet : c'est le Basic, sans haut-parleur (US-FW-021, décision #253).
    SoundRequests *soundRequests = nullptr;

    // Une `url` à jouer : le jingle du hub dans tout mode (US-FW-021 CA-1) ; le son d'une question comme un jingle, sauf sur un buzzer armé,
    // qui ignore le message en entier (US-FW-021 CA-7, US-FW-020 CA-4) ; l'image ne joue rien.
    bool IsUrlToPlay(const HubMessage &message) const
    {
        const bool isSoundOfAQuestionToPlay = message.Type() == "question_media" && message.Media() == "sound" && !buzzerBehavior.IsArmed();
        return (message.Type() == "play_sound_url" || isSoundOfAQuestionToPlay) && soundRequests != nullptr;
    }

public:
    HubMessageDispatcher(BuzzerBehavior &buzzerBehavior) : buzzerBehavior(buzzerBehavior)
    {
    }

    HubMessageDispatcher(BuzzerBehavior &buzzerBehavior, SoundRequests &soundRequests) : buzzerBehavior(buzzerBehavior), soundRequests(&soundRequests)
    {
    }

    void OnEliminated()
    {
        buzzerBehavior.OnEliminated();
        if (soundRequests)
            soundRequests->OnEliminated();
    }

    void OnLinkLost()
    {
        buzzerBehavior.OnLinkLost();
        if (soundRequests)
            soundRequests->OnLinkLost();
    }

    void OnLinkEstablished()
    {
        buzzerBehavior.OnLinkEstablished();
    }

    // `play_system_sound` et `play_sound_url` vont à la file, dans tout mode, sans toucher au mode, à l'écran ni à l'envoi (US-FW-021 CA-1).
    void Dispatch(const HubMessage &message)
    {
        if (message.Type() == "play_system_sound" && message.HasSoundId() && soundRequests)
            soundRequests->Enqueue(message.SoundId());
        else if (IsUrlToPlay(message))
            soundRequests->EnqueueUrl(message.Url());
        else
            Dispatch(message.Type());
    }

    static bool IsDisarming(const std::string &type)
    {
        return type == "question_title" || type == "question_result" || type == "game_completed" || type == "game_started" || type == "timer_end";
    }

    void Dispatch(const std::string &type)
    {
        if (type == "question_open")
            buzzerBehavior.OnQuestionOpen();
        else if (type == "question_choices")
            buzzerBehavior.OnQuestionChoices();
        else if (IsDisarming(type))
            buzzerBehavior.Disarm();
        else if (type == "buzz_unlocked")
            buzzerBehavior.OnBuzzUnlocked();
        else if (type == "buzz_locked")
            buzzerBehavior.OnBuzzLocked();
        else if (type == "buzz_invalidated")
            buzzerBehavior.OnBuzzInvalidated();
    }
};

#endif