#ifndef HUB_RELOCATION_H
#define HUB_RELOCATION_H

#include <optional>
#include <string>
#include "ConnectionEventListener.h"
#include "ConnectionOpener.h"
#include "HubAddress.h"
#include "HubLocation.h"
#include "HubSearch.h"
#include "SessionPoller.h"

class HubRelocation : public ConnectionEventListener, public SessionPoller
{
private:
    HubSearch &hubSearch;
    HubLocation &hubLocation;
    ConnectionOpener &connectionOpener;
    bool isConnectionLost = false;

public:
    HubRelocation(ConnectionEventListener &, SessionPoller &, HubSearch &hubSearch, HubLocation &hubLocation, ConnectionOpener &connectionOpener)
        : hubSearch(hubSearch), hubLocation(hubLocation), connectionOpener(connectionOpener)
    {
    }

    void OnConnectionEstablished() override
    {
        isConnectionLost = false;
        hubSearch.Stop();
    }

    void OnConnectionLost() override
    {
        isConnectionLost = true;
    }

    void OnMessageReceived(const std::string &) override
    {
    }

    void PollSession() override
    {
        if (!isConnectionLost)
            return;
        const std::optional<HubAddress> hub = hubSearch.Poll();
        if (!hub || *hub == hubLocation.Get())
            return;
        hubLocation.Set(*hub);
        connectionOpener.Open();
    }
};

#endif
