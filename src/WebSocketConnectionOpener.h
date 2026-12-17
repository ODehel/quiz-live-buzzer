#ifndef WEB_SOCKET_CONNECTION_OPENER_H
#define WEB_SOCKET_CONNECTION_OPENER_H

#include "BuzzerConfiguration.h"
#include "ConnectionOpener.h"

class WebSocketsClient;

// Ouvre `ws://<hôte>:<port><chemin>` vers le hub de la configuration enregistrée (US-FW-022 CA-8), lue à l'ouverture : `setup()` la remplit avant.
class WebSocketConnectionOpener : public ConnectionOpener
{
private:
    WebSocketsClient &client;
    const BuzzerConfiguration &configuration;
    const char *path;

public:
    WebSocketConnectionOpener(WebSocketsClient &client, const BuzzerConfiguration &configuration, const char *path)
        : client(client), configuration(configuration), path(path)
    {
    }

    void SetReconnectInterval(unsigned long milliseconds) override;
    void Open() override;
};

#endif
