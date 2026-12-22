#ifndef COUNTDOWN_ADJUSTER_H
#define COUNTDOWN_ADJUSTER_H

// Recale le chrono de la question affichée sur la valeur du hub (`timer_tick`, US-FW-011 CA-8) : `LcdRenderer` le demande, `RetainingScreen` porte le chrono.
// Règle dormante : le hub n'émet pas `timer_tick` (décision #246).
class CountdownAdjuster
{
public:
    virtual ~CountdownAdjuster() = default;
    virtual void AdjustCountdown(int remainingSeconds) = 0;
};

#endif
