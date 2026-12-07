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

public:
    HubMessageDispatcher(BuzzerBehavior &buzzerBehavior) : buzzerBehavior(buzzerBehavior)
    {
    }

    HubMessageDispatcher(BuzzerBehavior &buzzerBehavior, SoundQueue &soundQueue) : buzzerBehavior(buzzerBehavior)
    {
    }

    void OnEliminated()
    {
        buzzerBehavior.OnEliminated();
    }

    void OnLinkLost()
    {
        buzzerBehavior.OnLinkLost();
    }

    void OnLinkEstablished()
    {
        buzzerBehavior.OnLinkEstablished();
    }

    void Dispatch(const HubMessage &message)
    {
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