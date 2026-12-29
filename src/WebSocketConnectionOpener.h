#ifndef WEB_SOCKET_CONNECTION_OPENER_H
#define WEB_SOCKET_CONNECTION_OPENER_H

#include <string>
#include "ConnectionOpener.h"
#include "HubAddress.h"

class WebSocketsClient;

// Ouvre `wss://<hôte>:<port><chemin>` vers le hub trouvé sur le réseau (US-FW-023 CA-6), s'il présente le certificat épinglé (US-FW-025 CA-2) ; l'adresse et l'empreinte
// sont lues à l'ouverture : `setup()` les remplit avant.
class WebSocketConnectionOpener : public ConnectionOpener
{
private:
    WebSocketsClient &client;
    const HubAddress &hub;
    const std::string &hubFingerprint;
    const char *path;

public:
    WebSocketConnectionOpener(WebSocketsClient &client, const HubAddress &hub, const std::string &hubFingerprint, const char *path)
        : client(client), hub(hub), hubFingerprint(hubFingerprint), path(path)
    {
    }

    void SetReconnectInterval(unsigned long milliseconds) override;
    void SetHeartbeat(const HeartbeatSettings &settings) override;
    void Open() override;
};

#endif
