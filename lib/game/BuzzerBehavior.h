#ifndef BUZZER_BEHAVIOR_H
#define BUZZER_BEHAVIOR_H

#include "ArmedModeReader.h"
#include "HubMessageSender.h"
#include "LocalFeedback.h"

enum class Mode
{
    Inert,
    McqArmed,
    SpeedArmed
};

class BuzzerBehavior : public ArmedModeReader
{
private:
    Mode mode = Mode::Inert;
    HubMessageSender &hubMessageSender;
    LocalFeedback &localFeedback;
    bool isEliminated = false;
    bool isLinkCut = false;
    // « Invalidé pour cette question » (US-FW-003 CA-13, US-FW-012 CA-17, décision #112) : posé par `buzz_invalidated`. Ce n'est pas un mode (un appui y est
    // ignoré comme en Inerte) ; lu par `buzz_unlocked` et, par `IsInvalidated`, par le rendu.
    bool isInvalidated = false;
    void ArmFromInert(Mode armedMode)
    {
        if (!isEliminated && mode == Mode::Inert)
            mode = armedMode;
    }

    void Disarm()
    {
        mode = Mode::Inert;
    }

    // Le verrou est resté posé jusqu'au retour de l'envoi (US-FW-002 CA-3) ; un message qui n'est pas parti est réarmé dans le mode d'origine,
    // l'écran de la question revient, sans réessai : le joueur rappuie s'il le veut (US-FW-002 CA-10, US-FW-003 CA-11, décision #91).
    void RearmAfterUnsentPress(Mode pressedMode)
    {
        mode = pressedMode;
        localFeedback.RestoreScreenBeforePress();
    }

public:
    BuzzerBehavior(HubMessageSender &hubMessageSender, LocalFeedback &localFeedback) : hubMessageSender(hubMessageSender), localFeedback(localFeedback)
    {
    }

    bool IsArmed() const override
    {
        return mode != Mode::Inert;
    }

    bool IsInvalidated() const override
    {
        return isInvalidated;
    }

    void OnMcqPressed(char value)
    {
        if (isEliminated || isLinkCut)
            return;

        if (mode == Mode::McqArmed)
        {
            mode = Mode::Inert;
            localFeedback.AcknowledgeAnswer(value);
            if (!hubMessageSender.SendAnswer(value))
                RearmAfterUnsentPress(Mode::McqArmed);
        }
    }

    void OnBuzzPressed()
    {
        if (isEliminated || isLinkCut)
            return;

        if (mode == Mode::SpeedArmed)
        {
            mode = Mode::Inert;
            localFeedback.AcknowledgeBuzz();
            if (!hubMessageSender.SendBuzz())
                RearmAfterUnsentPress(Mode::SpeedArmed);
        }
    }

    void OnQuestionChoices()
    {
        ArmFromInert(Mode::McqArmed);
    }

    // Une question qui s'ouvre remet le buzzer à zéro avant de l'armer, même déjà armé (US-FW-003 CA-12, décision #101) ; un Éliminé ne s'arme pas.
    void OnQuestionOpen()
    {
        isInvalidated = false;
        Disarm();
        ArmFromInert(Mode::SpeedArmed);
    }

    void OnQuestionTitle()
    {
        Disarm();
    }

    void OnQuestionResult()
    {
        Disarm();
    }

    void OnGameCompleted()
    {
        Disarm();
    }

    // Une nouvelle partie repart d'un état propre (US-FW-019 CA-4) ; un Éliminé reste Inerte, il ne reçoit rien.
    void OnGameStarted()
    {
        Disarm();
    }

    void OnTimerEnd()
    {
        Disarm();
    }

    void OnBuzzLocked()
    {
        if (mode == Mode::SpeedArmed)
            mode = Mode::Inert;
    }

    void OnBuzzInvalidated()
    {
        isInvalidated = true;
    }

    void OnBuzzUnlocked()
    {
        if (!isInvalidated)
            ArmFromInert(Mode::SpeedArmed);
    }

    // Pendant la coupure (de la perte de la connexion établie à l'`auth_success` suivant), un appui est ignoré : ni envoi, ni verrou,
    // ni feedback local, et le mode est conservé (US-FW-015 CA-4, CA-7).
    void OnLinkLost()
    {
        isLinkCut = true;
    }

    void OnLinkEstablished()
    {
        isLinkCut = false;
        isInvalidated = false;
    }

    void OnEliminated()
    {
        isEliminated = true;
        mode = Mode::Inert;
    }
};

#endif