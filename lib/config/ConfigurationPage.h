#ifndef CONFIGURATION_PAGE_H
#define CONFIGURATION_PAGE_H

#include <string>
#include "ConfigurationStore.h"

// Une réponse de la page de configuration : le statut HTTP et la page HTML.
struct PageResponse
{
    int status{};
    std::string html;
};

// La page de configuration du buzzer (US-FW-022 CA-14 à CA-16).
class ConfigurationPage
{
private:
    ConfigurationStore &store;

public:
    explicit ConfigurationPage(ConfigurationStore &store) : store(store)
    {
    }

    PageResponse Get()
    {
        return {};
    }
};

#endif
