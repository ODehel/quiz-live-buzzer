#ifndef DEBOUNCED_BUTTON_READER_H
#define DEBOUNCED_BUTTON_READER_H

#include "ButtonReader.h"
#include "Clock.h"

class DebouncedButtonReader : public ButtonReader
{
private:
    ButtonReader &reader;
    Clock &clock;

public:
    DebouncedButtonReader(ButtonReader &reader, Clock &clock) : reader(reader), clock(clock)
    {
    }

    ButtonInput DeduceButton() override
    {
        return reader.DeduceButton();
    }
};

#endif
