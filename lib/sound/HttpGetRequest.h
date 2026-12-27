#ifndef HTTP_GET_REQUEST_H
#define HTTP_GET_REQUEST_H

#include <cstdint>
#include <optional>
#include <string>
#include "DecimalNumber.h"

// Le GET HTTP/1.1 d'un fichier du hub (US-FW-021 CA-12), sans Arduino : l'adaptateur de `HttpStream` se connecte à `host` et
// `port`, puis envoie `text`.
namespace HttpGetRequest
{
    struct Request
    {
        std::string host;
        uint16_t port = 0;
        std::string text;
    };

    // Le seul schéma lu, en minuscules : le hub ne parle plus que TLS et le jeton ne part jamais en clair (US-FW-025 CA-3).
    constexpr const char *httpsScheme = "https";
    constexpr const char *schemeSeparator = "://";
    constexpr size_t schemeSeparatorLength = 3;
    constexpr uint16_t defaultPort = 443;
    constexpr size_t maxPortDigits = 5;
    constexpr unsigned long maxPort = 65535;

    // Le port écrit dans l'`url` : de 1 à 65535, cinq chiffres au plus ; rien sinon.
    inline std::optional<uint16_t> PortOf(const std::string &digits)
    {
        const std::optional<unsigned long> port = DecimalNumber::Of(digits, maxPortDigits);
        if (!port || *port < 1 || *port > maxPort)
            return std::nullopt;
        return static_cast<uint16_t>(*port);
    }

    // Le GET de `url` (`https://hôte[:port][/chemin]`, port 443 et chemin `/` par défaut) avec l'en-tête
    // `Authorization: <authorization>` ; rien pour toute autre `url` (http, autre schéma, hôte vide, port illisible).
    inline std::optional<Request> For(const std::string &url, const std::string &authorization)
    {
        const size_t schemeEnd = url.find(schemeSeparator);
        if (schemeEnd == std::string::npos || url.compare(0, schemeEnd, httpsScheme) != 0)
            return std::nullopt;
        const std::string afterScheme = url.substr(schemeEnd + schemeSeparatorLength);
        const size_t slash = afterScheme.find('/');
        const std::string authority = afterScheme.substr(0, slash);
        const std::string path = slash == std::string::npos ? "/" : afterScheme.substr(slash);
        const size_t colon = authority.find(':');
        const std::string host = authority.substr(0, colon);
        const std::optional<uint16_t> port = colon == std::string::npos ? defaultPort : PortOf(authority.substr(colon + 1));
        if (host.empty() || !port)
            return std::nullopt;
        return Request{host, *port,
                       "GET " + path + " HTTP/1.1\r\nHost: " + authority + "\r\nAuthorization: " + authorization + "\r\nConnection: close\r\n\r\n"};
    }
}

#endif
