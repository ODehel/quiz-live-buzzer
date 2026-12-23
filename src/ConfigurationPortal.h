#ifndef CONFIGURATION_PORTAL_H
#define CONFIGURATION_PORTAL_H

#include <DNSServer.h>
#include <WebServer.h>
#include <esp_arduino_version.h>
#include "ConfigurationPage.h"
#include "ConfigurationRequests.h"

// Le portail captif du mode configuration (US-FW-022 CA-13) : un serveur DNS qui répond l'adresse du point d'accès à toute requête,
// et le serveur HTTP du port 80 qui sert la page de configuration à toute URL. Un `POST` est traité par `ConfigurationPage::Post` ; toute autre méthode reçoit la page.
class ConfigurationPortal
{
private:
    // Le gestionnaire unique du serveur : toute méthode, toute URL, transmises à `ConfigurationRequests`. Son corps passe par `raw` (morceaux de 1 436 octets),
    // jamais lu d'un bloc par le serveur (sans gestionnaire `raw`, `WebServer` alloue tout le corps annoncé) : 1 025 octets gardés au plus (constat 16).
    class PageHandler : public RequestHandler
    {
    private:
        ConfigurationRequests requests;

        // Arduino 2.0.17 (Basic) et 3.3.9 (Advance) ne déclarent pas les mêmes fonctions virtuelles : l'URL par copie ou par référence, et `canHandle` et `canRaw` sans ou avec le serveur.
        // En 3.3.9, `WebServer` n'appelle que ces deux dernières avec le serveur, et leur version de base rend faux sans appeler les anciennes : redéfinir les anciennes compile, mais toute page répond 404.
#if ESP_ARDUINO_VERSION_MAJOR >= 3
        using RequestUri = const String &;

    public:
        bool canHandle(WebServer &, HTTPMethod, RequestUri) override { return true; }
        bool canRaw(WebServer &, RequestUri) override { return true; }
#else
        using RequestUri = String;

    public:
        bool canHandle(HTTPMethod, RequestUri) override { return true; }
        bool canRaw(RequestUri) override { return true; }
#endif

        explicit PageHandler(ConfigurationPage &page) : requests(page)
        {
        }

        void raw(WebServer &server, RequestUri requestUri, HTTPRaw &raw) override;
        bool handle(WebServer &server, HTTPMethod requestMethod, RequestUri requestUri) override;
    };

    PageHandler pageHandler;
    DNSServer dnsServer;
    WebServer server{80};

public:
    explicit ConfigurationPortal(ConfigurationPage &page) : pageHandler(page)
    {
    }

    // Une fois le point d'accès ouvert : le DNS répond son adresse.
    void Begin();
    // À chaque tour de `loop()` en mode configuration.
    void HandleRequests();
};

#endif
