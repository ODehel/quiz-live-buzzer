#ifndef BUZZED_STATE_H
#define BUZZED_STATE_H

// L'état « ce buzzer a buzzé » (US-FW-012 CA-7), partagé par les producteurs d'écran : `ScreenLocalFeedback` le pose à l'appui local et rend celui d'avant si le buzz n'est pas parti,
// `LcdRenderer` le lit pour un `question_result` SPEED (US-FW-013 CA-8, CA-9) et le remet à faux.
class BuzzedState
{
private:
    bool buzzed = false;

public:
    bool HasBuzzed() const
    {
        return buzzed;
    }

    void MarkBuzzed()
    {
        buzzed = true;
    }

    void Reset()
    {
        buzzed = false;
    }
};

#endif
