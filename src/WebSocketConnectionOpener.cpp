#include "WebSocketConnectionOpener.h"
#include "PinnedWebSocketsNetwork.h"
#include "WebSocketsClient.h"

void WebSocketConnectionOpener::SetReconnectInterval(unsigned long milliseconds)
{
    client.setReconnectInterval(milliseconds);
}

void WebSocketConnectionOpener::Open()
{
    PinnedWebSocketsNetwork::UseHubFingerprint(hubFingerprint);
    // Sans empreinte pour la bibliothèque : c'est sa couche réseau, la nôtre, qui la vérifie, à chaque reconnexion comprise.
    client.beginSSL(hub.host.c_str(), hub.port, path);
}
