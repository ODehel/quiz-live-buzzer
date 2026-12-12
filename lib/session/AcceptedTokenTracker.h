#ifndef ACCEPTED_TOKEN_TRACKER_H
#define ACCEPTED_TOKEN_TRACKER_H

#include <string>
#include "CurrentTokenReader.h"

// Le jeton courant du buzzer : le dernier accepté par le hub (US-FW-021 CA-12, constat 11).
class AcceptedTokenTracker : public CurrentTokenReader
{
public:
    void OnTokenSent(const std::string &)
    {
    }

    std::string CurrentToken() const override
    {
        return "";
    }
};

#endif
