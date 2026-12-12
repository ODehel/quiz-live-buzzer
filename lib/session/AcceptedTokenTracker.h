#ifndef ACCEPTED_TOKEN_TRACKER_H
#define ACCEPTED_TOKEN_TRACKER_H

#include <string>
#include "CurrentTokenReader.h"

// Le jeton courant du buzzer : le dernier accepté par le hub (US-FW-021 CA-12, constat 11).
class AcceptedTokenTracker : public CurrentTokenReader
{
private:
    std::string sentToken;
    std::string acceptedToken;

public:
    void OnTokenSent(const std::string &token)
    {
        sentToken = token;
    }

    void OnAuthSuccess()
    {
        acceptedToken = sentToken;
    }

    std::string CurrentToken() const override
    {
        return acceptedToken;
    }
};

#endif
