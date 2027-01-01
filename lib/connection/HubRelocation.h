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

// Suit un hub qui change d'adresse pendant une coupure (US-FW-006 CA-13, US-FW-023 CA-8) : d'une connexion perdue, ou d'un essai raté, à la connexion suivante,
// le hub est cherché à chaque tour ; une réponse venue d'ailleurs est adoptée, et le WebSocket rouvert vers elle sans attendre l'essai suivant.
// Enveloppe le gestionnaire de connexion, à qui tout est transmis : l'écran, les appuis et le login n'en savent rien.
class HubRelocation : public ConnectionEventListener, public SessionPoller
{
private:
    ConnectionEventListener &connectionEventListener;
    SessionPoller &sessionPoller;
    HubSearch &hubSearch;
    HubLocation &hubLocation;
    ConnectionOpener &connectionOpener;
    bool isConnectionLost = false;

    void FollowTheHub()
    {
        const std::optional<HubAddress> hub = hubSearch.Poll();
        if (!hub || *hub == hubLocation.Get())
            return;
        hubLocation.Set(*hub);
        connectionOpener.Open();
    }

public:
    HubRelocation(ConnectionEventListener &connectionEventListener, SessionPoller &sessionPoller, HubSearch &hubSearch, HubLocation &hubLocation, ConnectionOpener &connectionOpener)
        : connectionEventListener(connectionEventListener), sessionPoller(sessionPoller), hubSearch(hubSearch), hubLocation(hubLocation), connectionOpener(connectionOpener)
    {
    }

    void OnConnectionEstablished() override
    {
        isConnectionLost = false;
        hubSearch.Stop();
        connectionEventListener.OnConnectionEstablished();
    }

    void OnConnectionLost() override
    {
        isConnectionLost = true;
        connectionEventListener.OnConnectionLost();
    }

    void OnMessageReceived(const std::string &message) override
    {
        connectionEventListener.OnMessageReceived(message);
    }

    // La recherche d'abord : un login refusé, recueilli ensuite, arrête le réseau, et plus rien ne doit partir après (US-FW-006 CA-10).
    void PollSession() override
    {
        if (isConnectionLost)
            FollowTheHub();
        sessionPoller.PollSession();
    }
};

#endif
