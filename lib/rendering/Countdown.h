#ifndef COUNTDOWN_H
#define COUNTDOWN_H

#include <optional>

// Le chrono d'une question (US-FW-011 CA-7, décision #246), en objet valeur : il ne lit aucune horloge et ne se dessine pas. `At` rend le même chrono à l'heure du tour.
// Le départ est l'heure du premier `At` : un écran est affiché avant que l'heure de son tour soit donnée à l'animateur (`RetainingScreen::Animate`).
class Countdown
{
private:
    static constexpr unsigned long MillisecondsPerSecond = 1000;

    int startingSeconds;
    int totalSeconds;
    int seconds;
    std::optional<unsigned long> startedAt = std::nullopt;

public:
    // `startingSeconds` : ce qu'il reste au départ ; `totalSeconds` : le temps de la question, que l'anneau plein représente.
    Countdown(int startingSeconds, int totalSeconds) : startingSeconds(startingSeconds), totalSeconds(totalSeconds), seconds(startingSeconds)
    {
    }

    // La valeur affichée : le temps restant arrondi au supérieur, soit le départ moins les secondes entières écoulées.
    int Seconds() const
    {
        return seconds;
    }

    // Le temps écoulé est une différence non signée (US-FW-016 CA-1).
    Countdown At(unsigned long nowMilliseconds) const
    {
        Countdown current = *this;
        if (!startedAt)
            current.startedAt = nowMilliseconds;
        const unsigned long elapsedSeconds = (nowMilliseconds - *current.startedAt) / MillisecondsPerSecond;
        current.seconds = startingSeconds - static_cast<int>(elapsedSeconds);
        return current;
    }
};

#endif
