#ifndef WEB_SOCKET_CONNECTION_OPENER_H
#define WEB_SOCKET_CONNECTION_OPENER_H

#include "ConnectionOpener.h"
#include "HubAddress.h"

class WebSocketsClient;

// Ouvre `ws://<hôte>:<port><chemin>` vers le hub trouvé sur le réseau (US-FW-023 CA-6), lu à l'ouverture : `setup()` le remplit avant.
class WebSocketConnectionOpener : public ConnectionOpener
{
private:
    WebSocketsClient &client;
    const HubAddress &hub;
    const char *path;

public:
    WebSocketConnectionOpener(WebSocketsClient &client, const HubAddress &hub, const char *path)
        : client(client), hub(hub), path(path)
    {
    }

    void SetReconnectInterval(unsigned long milliseconds) override;
    void Open() override;
};

#endif
