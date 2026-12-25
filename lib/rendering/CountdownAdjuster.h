#ifndef COUNTDOWN_ADJUSTER_H
#define COUNTDOWN_ADJUSTER_H

// Recale le chrono de la question affichée sur la valeur du hub (`timer_tick`, US-FW-011 CA-8) : `LcdRenderer` le demande, `RetainingScreen` porte le chrono.
// Le hub émet `timer_tick` toutes les 5 s pendant le minuteur d'une question (hub PR #443, décision #259) : la règle est active.
class CountdownAdjuster
{
public:
    virtual ~CountdownAdjuster() = default;
    virtual void AdjustCountdown(int remainingSeconds) = 0;
};

#endif
