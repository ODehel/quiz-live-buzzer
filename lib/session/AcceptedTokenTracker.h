#ifndef ACCEPTED_TOKEN_TRACKER_H
#define ACCEPTED_TOKEN_TRACKER_H

#include <deque>
#include <string>
#include "CurrentTokenReader.h"

// Le jeton courant du buzzer : le dernier accepté par le hub (US-FW-021 CA-12, constat 11).
class AcceptedTokenTracker : public CurrentTokenReader
{
private:
    std::deque<std::string> tokensWaitingForTheirReply;
    std::string acceptedToken;

public:
    void OnConnectionOpened()
    {
        tokensWaitingForTheirReply.clear();
    }

    void OnTokenSent(const std::string &token)
    {
        tokensWaitingForTheirReply.push_back(token);
    }

    void OnAuthSuccess()
    {
        if (tokensWaitingForTheirReply.empty())
            return;
        acceptedToken = tokensWaitingForTheirReply.front();
        tokensWaitingForTheirReply.pop_front();
    }

    std::string CurrentToken() const override
    {
        return acceptedToken;
    }
};

#endif
