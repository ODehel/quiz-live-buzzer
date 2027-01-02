#ifndef TLS_PEER_H
#define TLS_PEER_H

#include <cstdint>
#include <string>

// L'autre bout d'une connexion TLS au certificat auto-signé : la connexion s'ouvre avec n'importe quel certificat, `Presents` dit ensuite si c'est celui attendu.
class TlsPeer
{
public:
    virtual ~TlsPeer() = default;
    // La connexion TCP puis la poignée de main TLS ; faux si l'une des deux échoue.
    virtual bool Open(const char *host, uint16_t port, int32_t timeoutMilliseconds) = 0;
    // Vrai si le SHA-256 du certificat présenté est cette empreinte.
    virtual bool Presents(const std::string &fingerprint) = 0;
    virtual void Close() = 0;
};

#endif
