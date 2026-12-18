#ifndef CONFIGURATION_REQUESTS_H
#define CONFIGURATION_REQUESTS_H

#include <cstddef>
#include <string>
#include "ConfigurationPage.h"
#include "FormBodyBuffer.h"

// Les requêtes du portail de configuration (US-FW-022 CA-13 à CA-15) : le corps reçu par morceaux, puis la réponse de la page.
// Le corps est pris à chaque réponse, même sans `POST`, et à l'abandon : rien n'en reste pour la requête suivante, dont le corps peut ne pas passer
// par morceaux (`multipart/form-data`, constat 16).
class ConfigurationRequests
{
private:
    ConfigurationPage &page;
    FormBodyBuffer body;

public:
    explicit ConfigurationRequests(ConfigurationPage &page) : page(page)
    {
    }

    // Le début d'un corps, de la taille annoncée par `Content-Length`.
    void BodyStarted(size_t announcedLength)
    {
        body.Start(announcedLength);
    }

    // Un morceau du corps en cours.
    void BodyReceived(const char *data, size_t size)
    {
        body.Append(data, size);
    }

    // Le corps en cours interrompu : le serveur ne répond pas à cette requête.
    void BodyAborted()
    {
        body.Take();
    }

    // La réponse à une requête complète : `isPost` pour un `POST`, sa taille annoncée par `Content-Length`.
    PageResponse Respond(bool isPost, size_t announcedLength)
    {
        const std::string received = body.Take();
        if (isPost)
            return page.Post(announcedLength, [&received]() { return received; });
        return page.Get();
    }
};

#endif
