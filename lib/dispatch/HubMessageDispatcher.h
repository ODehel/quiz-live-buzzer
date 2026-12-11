#ifndef HUB_MESSAGE_DISPATCHER_H
#define HUB_MESSAGE_DISPATCHER_H

#include <string>
#include "BuzzerBehavior.h"
#include "HubMessage.h"
#include "SoundQueue.h"

class HubMessageDispatcher
{
private:
    BuzzerBehavior &buzzerBehavior;
    // Sans file, ni `play_system_sound` ni le son d'un `question_media` n'ont d'effet : le câblage de `main.cpp` n'en a pas encore (US-FW-021, code dormant).
    SoundQueue *soundQueue = nullptr;

    // Le son d'une question se joue comme un jingle, sauf sur un buzzer armé, qui ignore le message en entier (US-FW-021 CA-7, US-FW-020 CA-4) ; l'image ne joue rien.
    bool IsSoundOfAQuestionToPlay(const HubMessage &message) const
    {
        return message.Type() == "question_media" && message.Media() == "sound" && !buzzerBehavior.IsArmed() && soundQueue != nullptr;
    }

public:
    HubMessageDispatcher(BuzzerBehavior &buzzerBehavior) : buzzerBehavior(buzzerBehavior)
    {
    }

    HubMessageDispatcher(BuzzerBehavior &buzzerBehavior, SoundQueue &soundQueue) : buzzerBehavior(buzzerBehavior), soundQueue(&soundQueue)
    {
    }

    void OnEliminated()
    {
        buzzerBehavior.OnEliminated();
        if (soundQueue)
            soundQueue->OnEliminated();
    }

    void OnLinkLost()
    {
        buzzerBehavior.OnLinkLost();
        if (soundQueue)
            soundQueue->OnLinkLost();
    }

    void OnLinkEstablished()
    {
        buzzerBehavior.OnLinkEstablished();
    }

    // `play_system_sound` va à la file, dans tout mode, sans toucher au mode, à l'écran ni à l'envoi (US-FW-021 CA-1).
    void Dispatch(const HubMessage &message)
    {
        if (message.Type() == "play_system_sound" && message.HasSoundId() && soundQueue)
            soundQueue->Enqueue(message.SoundId());
        else if (IsSoundOfAQuestionToPlay(message))
            soundQueue->EnqueueUrl(message.Url());
        else if (message.Type() == "play_sound_url" && soundQueue)
            soundQueue->EnqueueUrl(message.Url());
        else
            Dispatch(message.Type());
    }

    void Dispatch(const std::string &type)
    {
        if (type == "question_open")
            buzzerBehavior.OnQuestionOpen();
        else if (type == "question_choices")
            buzzerBehavior.OnQuestionChoices();
        else if (type == "question_title")
            buzzerBehavior.OnQuestionTitle();
        else if (type == "question_result")
            buzzerBehavior.OnQuestionResult();
        else if (type == "game_completed")
            buzzerBehavior.OnGameCompleted();
        else if (type == "game_started")
            buzzerBehavior.OnGameStarted();
        else if (type == "timer_end")
            buzzerBehavior.OnTimerEnd();
        else if (type == "buzz_unlocked")
            buzzerBehavior.OnBuzzUnlocked();
        else if (type == "buzz_locked")
            buzzerBehavior.OnBuzzLocked();
        else if (type == "buzz_invalidated")
            buzzerBehavior.OnBuzzInvalidated();
    }
};

#endif