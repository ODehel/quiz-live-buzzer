#ifndef PINNED_WEB_SOCKETS_NETWORK_H
#define PINNED_WEB_SOCKETS_NETWORK_H

#include <string>

// La couche réseau de la bibliothèque WebSockets (US-FW-025 CA-2), compilée avec `WEBSOCKETS_NETWORK_TYPE=10` : elle déclare `WebSocketsNetworkClient` et
// `WebSocketsNetworkClientSecure`, définies dans `PinnedWebSocketsNetwork.cpp` au-dessus de `PinnedTlsClient`. Avec sa couche ESP32, une empreinte est inutilisable :
// elle n'appelle pas `setInsecure()` (la connexion échoue) et cherche l'adresse du hub dans le certificat.
namespace PinnedWebSocketsNetwork
{
    // À appeler avant d'ouvrir le WebSocket : la bibliothèque construit elle-même un client, sans argument, à chaque connexion et reconnexion.
    void UseHubFingerprint(const std::string &fingerprint);
}

#endif
