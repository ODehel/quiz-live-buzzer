#ifndef PINNED_TLS_CLIENT_H
#define PINNED_TLS_CLIENT_H

#include <WiFiClientSecure.h>
#include <cstdint>
#include <string>

// Le client TLS de toutes les connexions au hub (US-FW-025) : login, WebSocket, son et photo. Le certificat du hub est auto-signé : aucune autorité n'est vérifiée
// (`setInsecure`), seul compte son SHA-256, comparé par `verify` du framework avant que `connect` ne rende un succès (CA-7). S'il diffère, la connexion est fermée et
// `connect` rend 0, comme pour un hub injoignable : l'appelant n'a pas de quoi envoyer un octet (CA-8). Aucune connexion en clair.
// Chaque connexion écrit une ligne `TLS: ...` sur le port série, sans secret.
class PinnedTlsClient : public WiFiClientSecure
{
private:
    std::string hubFingerprint;

    int ConnectPinned(const char *host, uint16_t port, int32_t timeoutMilliseconds);

public:
    // Garde sa copie de l'empreinte : une tâche de connexion peut survivre à qui l'a lancée.
    explicit PinnedTlsClient(const std::string &hubFingerprint);

    // Les quatre `connect` virtuels du framework, tous épinglés ; les autres surcharges (autorité, certificat client, clé partagée) sont masquées par ceux-ci.
    int connect(IPAddress ip, uint16_t port) override;
    int connect(IPAddress ip, uint16_t port, int32_t timeoutMilliseconds) override;
    int connect(const char *host, uint16_t port) override;
    int connect(const char *host, uint16_t port, int32_t timeoutMilliseconds) override;
};

#endif
