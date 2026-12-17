#include <WiFi.h>
#include "ConfigurationPortal.h"

namespace
{
    constexpr uint16_t DnsPort = 53;

    // UTF-8 déclaré aussi dans l'en-tête de la réponse (US-FW-022 constat 14). La page est envoyée avec sa longueur : aucun octet coupé.
    void Send(WebServer &server, const PageResponse &response)
    {
        server.send_P(response.status, "text/html; charset=utf-8", response.html.data(), response.html.size());
    }

    // La taille annoncée par `Content-Length` ; une valeur négative devient une taille énorme, donc refusée (413).
    size_t AnnouncedLength(WebServer &server)
    {
        return static_cast<size_t>(server.clientContentLength());
    }
}

bool ConfigurationPortal::PageHandler::canHandle(HTTPMethod, String)
{
    return true;
}

bool ConfigurationPortal::PageHandler::canRaw(String)
{
    return true;
}

void ConfigurationPortal::PageHandler::raw(WebServer &server, String, HTTPRaw &raw)
{
    if (raw.status == RAW_START)
        body.Start(AnnouncedLength(server));
    else if (raw.status == RAW_WRITE)
        body.Append(reinterpret_cast<const char *>(raw.buf), raw.currentSize);
    else if (raw.status == RAW_ABORTED)
        body.Take(); // corps interrompu : le serveur ne répond pas, rien n'en reste pour la requête suivante
}

bool ConfigurationPortal::PageHandler::handle(WebServer &server, HTTPMethod requestMethod, String)
{
    // Pris à chaque requête, même sans `POST` : rien n'en reste pour la suivante (un formulaire `multipart` ne passe pas par `raw`).
    const std::string received = body.Take();
    if (requestMethod == HTTP_POST)
        Send(server, page.Post(AnnouncedLength(server), [&received]() { return received; }));
    else
        Send(server, page.Get());
    return true;
}

void ConfigurationPortal::Begin()
{
    dnsServer.start(DnsPort, "*", WiFi.softAPIP());
    server.addHandler(&pageHandler);
    server.begin();
}

void ConfigurationPortal::HandleRequests()
{
    dnsServer.processNextRequest();
    server.handleClient();
}
