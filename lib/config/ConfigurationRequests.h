#ifndef CONFIGURATION_REQUESTS_H
#define CONFIGURATION_REQUESTS_H

#include <cstddef>
#include "ConfigurationPage.h"
#include "FormBodyBuffer.h"

// Les requêtes du portail de configuration (US-FW-022 CA-13 à CA-15) : le corps reçu par morceaux, puis la réponse de la page.
class ConfigurationRequests
{
private:
    ConfigurationPage &page;

public:
    explicit ConfigurationRequests(ConfigurationPage &page) : page(page)
    {
    }

    // Le début d'un corps, de la taille annoncée par `Content-Length`.
    void BodyStarted([[maybe_unused]] size_t announcedLength)
    {
    }

    // Un morceau du corps en cours.
    void BodyReceived([[maybe_unused]] const char *data, [[maybe_unused]] size_t size)
    {
    }

    // La réponse à une requête complète : `isPost` pour un `POST`, sa taille annoncée par `Content-Length`.
    PageResponse Respond([[maybe_unused]] bool isPost, [[maybe_unused]] size_t announcedLength)
    {
        return page.Get();
    }
};

#endif
