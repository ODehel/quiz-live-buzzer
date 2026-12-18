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

    // La taille annoncée par `Content-Length`. Une valeur négative n'est pas refusée par 413 : `WebServer` compare la taille lue (`size_t`) à l'annoncée (`int`),
    // lit donc jusqu'au délai du client, puis abandonne (`RAW_ABORTED`) et ferme sans réponse ; rien n'est gardé, la taille convertie dépassant la borne (constat 16).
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
        requests.BodyStarted(AnnouncedLength(server));
    else if (raw.status == RAW_WRITE)
        requests.BodyReceived(reinterpret_cast<const char *>(raw.buf), raw.currentSize);
    else if (raw.status == RAW_ABORTED)
        requests.BodyAborted();
}

bool ConfigurationPortal::PageHandler::handle(WebServer &server, HTTPMethod requestMethod, String)
{
    Send(server, requests.Respond(requestMethod == HTTP_POST, AnnouncedLength(server)));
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
