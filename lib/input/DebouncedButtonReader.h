#ifndef DEBOUNCED_BUTTON_READER_H
#define DEBOUNCED_BUTTON_READER_H

#include "ButtonReader.h"
#include "Clock.h"

namespace ButtonDebounce
{
    // Fenêtre d'ignorance après un changement accepté (US-FW-001 CA-9, décision #202). Point de départ,
    // à constater sur le vrai microrupteur.
    constexpr unsigned long WindowMilliseconds = 30;
}

// Filtre les rebonds d'un bouton : un premier changement de lecture est pris tout de suite, les suivants sont
// ignorés tant que la fenêtre ouverte par le dernier changement accepté n'est pas écoulée. Un changement refusé
// n'est pas mémorisé : la lecture suivante est comparée à la dernière lecture acceptée.
class DebouncedButtonReader : public ButtonReader
{
private:
    ButtonReader &reader;
    Clock &clock;
    ButtonInput acceptedButton = ButtonInput::Unknown;
    bool hasAcceptedChange = false;
    unsigned long acceptedAt = 0;

public:
    DebouncedButtonReader(ButtonReader &reader, Clock &clock) : reader(reader), clock(clock)
    {
    }

    ButtonInput DeduceButton() override
    {
        ButtonInput currentButton = reader.DeduceButton();

        if (currentButton != acceptedButton)
        {
            unsigned long now = clock.NowMilliseconds();

            if (!hasAcceptedChange || now - acceptedAt >= ButtonDebounce::WindowMilliseconds)
            {
                acceptedButton = currentButton;
                hasAcceptedChange = true;
                acceptedAt = now;
            }
        }

        return acceptedButton;
    }
};

#endif
