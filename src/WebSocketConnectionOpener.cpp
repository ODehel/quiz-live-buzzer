#include "WebSocketConnectionOpener.h"
#include "PinnedWebSocketsNetwork.h"
#include "WebSocketsClient.h"

void WebSocketConnectionOpener::SetReconnectInterval(unsigned long milliseconds)
{
    client.setReconnectInterval(milliseconds);
}

void WebSocketConnectionOpener::SetHeartbeat(const HeartbeatSettings &settings)
{
    // La bibliothèque garde ces réglages d'une reconnexion à l'autre : un appel avant `beginSSL` suffit.
    client.enableHeartbeat(settings.pingIntervalMilliseconds, settings.pongTimeoutMilliseconds, settings.missedPongsBeforeDisconnect);
}

void WebSocketConnectionOpener::Open()
{
    // Vers une nouvelle adresse pendant une coupure, un client peut rester d'un essai précédent : `beginSSL` l'oublierait sans le libérer. Au démarrage, sans effet.
    client.disconnect();
    const HubAddress hub = hubLocation.Get();
    PinnedWebSocketsNetwork::UseHubFingerprint(hubFingerprint);
    // Sans empreinte pour la bibliothèque : c'est sa couche réseau, la nôtre, qui la vérifie, à chaque reconnexion comprise.
    client.beginSSL(hub.host.c_str(), hub.port, path);
}
