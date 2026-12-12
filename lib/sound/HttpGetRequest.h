#ifndef HTTP_GET_REQUEST_H
#define HTTP_GET_REQUEST_H

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string>

// Le GET HTTP/1.1 d'un fichier du hub (US-FW-021 CA-12), sans Arduino : l'adaptateur de `HttpStream` se connecte à `host` et
// `port`, puis envoie `text`.
namespace HttpGetRequest
{
    struct Request
    {
        std::string host;
        uint16_t port;
        std::string text;
    };

    constexpr const char *scheme = "http://";
    constexpr size_t schemeLength = 7;
    constexpr uint16_t defaultPort = 80;
    constexpr long maxPort = 65535;

    // Le port écrit dans l'`url` : de 1 à 65535, cinq chiffres au plus ; rien sinon.
    inline std::optional<uint16_t> PortOf(const std::string &digits)
    {
        const bool isNumber = !digits.empty() && digits.size() <= 5 &&
                              std::all_of(digits.begin(), digits.end(), [](char character)
                                          { return std::isdigit(static_cast<unsigned char>(character)) != 0; });
        const long port = isNumber ? std::atol(digits.c_str()) : 0;
        if (port < 1 || port > maxPort)
            return std::nullopt;
        return static_cast<uint16_t>(port);
    }

    // Le GET de `url` (`http://hôte[:port][/chemin]`, port 80 et chemin `/` par défaut) avec l'en-tête
    // `Authorization: <authorization>` ; rien pour toute autre `url` (https, autre schéma, hôte vide, port illisible).
    inline std::optional<Request> For(const std::string &url, const std::string &authorization)
    {
        if (url.compare(0, schemeLength, scheme) != 0)
            return std::nullopt;
        const std::string afterScheme = url.substr(schemeLength);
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
