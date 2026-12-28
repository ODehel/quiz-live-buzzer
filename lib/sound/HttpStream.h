#ifndef HTTP_STREAM_H
#define HTTP_STREAM_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

// Le port du client HTTP qui reçoit une réponse en flux (US-FW-021 CA-12), tel que `JingleDownloader` le lit. Aucun appel ne
// bloque (CA-10) : `Get` envoie la requête et rend la main, la suite se lit à chaque tour du son.
class HttpStream
{
public:
    virtual ~HttpStream() = default;

    // Envoie `GET url` avec l'en-tête `Authorization: <authorization>`.
    virtual void Get(const std::string &url, const std::string &authorization) = 0;

    // Rien tant que la réponse n'est pas arrivée ; puis son statut, ou un code négatif si le serveur est injoignable ou si la
    // réponse ne peut pas être lue (`url` autre que `https://`, connexion fermée avant la fin de l'en-tête, en-tête illisible,
    // corps en `Transfer-Encoding`).
    virtual std::optional<int> Status() = 0;

    // Copie dans `bytes` au plus `capacity` octets du corps déjà reçus, et rend leur nombre ; 0 si rien n'est disponible.
    // Une capacité nulle est permise (sortie pleine) : rien n'est lu, 0 est rendu.
    virtual size_t Read(uint8_t *bytes, size_t capacity) = 0;

    // Vrai quand la réponse est finie et que tous ses octets ont été lus.
    virtual bool IsEnded() = 0;

    // Vrai si la réponse est entière : tous les octets annoncés par `Content-Length` sont arrivés (ou aucun n'était annoncé). Faux si la connexion s'est fermée avant la fin du corps :
    // `IsEnded` est alors vrai quand même, ce qui est arrivé est gardé pour un son (constat 18), mais une photo coupée n'est jamais montrée (US-FW-020 CA-8).
    virtual bool IsComplete() = 0;

    // Ferme la connexion ; plus rien n'est reçu ensuite.
    virtual void Close() = 0;
};

#endif
