#ifndef WEB_SOCKET_CONNECTION_OPENER_H
#define WEB_SOCKET_CONNECTION_OPENER_H

#include <string>
#include "ConnectionOpener.h"
#include "HubLocation.h"

class WebSocketsClient;

// Ouvre `wss://<hôte>:<port><chemin>` vers le hub trouvé sur le réseau (US-FW-023 CA-6), s'il présente le certificat épinglé (US-FW-025 CA-2) ; l'adresse et l'empreinte
// sont lues à l'ouverture : `setup()` les remplit avant. Ouvrir de nouveau, vers un hub qui a changé d'adresse (US-FW-023 CA-8), abandonne la connexion précédente.
class WebSocketConnectionOpener : public ConnectionOpener
{
private:
    WebSocketsClient &client;
    const HubLocation &hubLocation;
    const std::string &hubFingerprint;
    const char *path;

public:
    WebSocketConnectionOpener(WebSocketsClient &client, const HubLocation &hubLocation, const std::string &hubFingerprint, const char *path)
        : client(client), hubLocation(hubLocation), hubFingerprint(hubFingerprint), path(path)
    {
    }

    void SetReconnectInterval(unsigned long milliseconds) override;
    void SetHeartbeat(const HeartbeatSettings &settings) override;
    void Open() override;
};

#endif
