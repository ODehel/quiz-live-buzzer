#ifndef HTTP_CONNECTION_H
#define HTTP_CONNECTION_H

#include <cstddef>
#include <cstdint>
#include <string>

// La connexion au hub d'une seule requête, telle que `BoundedHttpPost` s'en sert. Elle se ferme quand elle est détruite.
class HttpConnection
{
public:
    virtual ~HttpConnection() = default;
    // Bloquant ; faux si le hub est injoignable ou si son certificat n'est pas celui attendu.
    virtual bool Open(const std::string &host, uint16_t port, unsigned long timeoutMilliseconds) = 0;
    // Faux si tout n'est pas parti.
    virtual bool Write(const std::string &text) = 0;
    // Copie dans `bytes` au plus `capacity` octets déjà reçus et rend leur nombre, sans attendre ; 0 si rien n'est arrivé.
    virtual size_t Read(uint8_t *bytes, size_t capacity) = 0;
    // Faux une fois la connexion fermée et tous ses octets lus. Une fermeture que l'adaptateur ne voit pas laisse vrai : l'appelant garde son délai.
    virtual bool IsOpen() = 0;
};

#endif
