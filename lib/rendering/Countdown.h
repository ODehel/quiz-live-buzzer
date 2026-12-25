#ifndef COUNTDOWN_H
#define COUNTDOWN_H

#include <algorithm>
#include <optional>

// Le chrono d'une question (US-FW-011 CA-7, décision #246), en objet valeur : il ne lit aucune horloge et ne se dessine pas. `At` rend le même chrono à l'heure du tour.
// Le départ est l'heure du premier `At` : un écran est affiché avant que l'heure de son tour soit donnée à l'animateur (`RetainingScreen::Animate`).
class Countdown
{
private:
    static constexpr unsigned long MillisecondsPerSecond = 1000;
    static constexpr int UrgentSeconds = 5;

    int startingSeconds;
    int totalSeconds;
    int seconds;
    std::optional<unsigned long> startedAt = std::nullopt;

public:
    // `startingSeconds` : ce qu'il reste au départ (négatif : 0, le hub n'en envoie pas) ; `totalSeconds` : le temps de la question, que l'anneau plein représente.
    Countdown(int startingSeconds, int totalSeconds) : startingSeconds(std::max(startingSeconds, 0)), totalSeconds(totalSeconds), seconds(this->startingSeconds)
    {
    }

    // Le temps de la question, que l'anneau plein représente : `buzz_locked` le reprend du chrono de l'ouverture pour que son anneau soit la même part (US-FW-012 CA-3).
    int TotalSeconds() const
    {
        return totalSeconds;
    }

    // La valeur affichée : le temps restant arrondi au supérieur, soit le départ moins les secondes entières écoulées.
    int Seconds() const
    {
        return seconds;
    }

    // Les dernières secondes, où le chrono passe en rose.
    bool IsUrgent() const
    {
        return seconds <= UrgentSeconds;
    }

    // La part de l'anneau, de 0 à 1 : la seconde affichée sur le temps total de la question. Un total plus petit que ce qui reste (le hub n'en envoie pas) donne un anneau plein.
    float RemainingShare() const
    {
        if (seconds == 0)
            return 0.0f;
        return seconds < totalSeconds ? static_cast<float>(seconds) / static_cast<float>(totalSeconds) : 1.0f;
    }

    // Le temps écoulé est une différence non signée (US-FW-016 CA-1) ; à 0 s le chrono est arrêté, il ne relit plus l'heure.
    Countdown At(unsigned long nowMilliseconds) const
    {
        if (seconds == 0)
            return *this;
        Countdown current = *this;
        if (!startedAt)
            current.startedAt = nowMilliseconds;
        const unsigned long elapsedSeconds = (nowMilliseconds - *current.startedAt) / MillisecondsPerSecond;
        current.seconds = elapsedSeconds < static_cast<unsigned long>(startingSeconds) ? startingSeconds - static_cast<int>(elapsedSeconds) : 0;
        return current;
    }

    // Le même chrono, reparti de `remainingSeconds` au prochain `At` (`timer_tick`, US-FW-011 CA-8) ; l'anneau reste la part du même temps total.
    Countdown AdjustedTo(int remainingSeconds) const
    {
        return Countdown{remainingSeconds, totalSeconds};
    }

    // Le même chrono tenu à la seconde qu'il affiche, sans heure de départ : « Buzz envoyé » et « X a buzzé » le montrent figé (US-FW-012 CA-3, décision #246).
    // Ces écrans ne le font pas décompter (`RetainingScreen` n'avance que celui de l'écran qui décompte) ; l'anneau garde le total de la question.
    Countdown Held() const
    {
        return Countdown{seconds, totalSeconds};
    }

    bool operator==(const Countdown &other) const
    {
        return startingSeconds == other.startingSeconds && totalSeconds == other.totalSeconds && seconds == other.seconds && startedAt == other.startedAt;
    }
};

#endif
