#ifndef HTTP_GET_REQUEST_H
#define HTTP_GET_REQUEST_H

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

    constexpr uint16_t defaultPort = 80;

    // Le GET de `url` (`http://hôte[:port][/chemin]`, port 80 et chemin `/` par défaut) avec l'en-tête `Authorization: <authorization>`.
    inline std::optional<Request> For(const std::string &url, const std::string &authorization)
    {
        const std::string afterScheme = url.substr(7);
        const size_t slash = afterScheme.find('/');
        const std::string authority = afterScheme.substr(0, slash);
        const std::string path = slash == std::string::npos ? "/" : afterScheme.substr(slash);
        const size_t colon = authority.find(':');
        const std::string host = authority.substr(0, colon);
        const auto port = colon == std::string::npos ? defaultPort : static_cast<uint16_t>(std::atoi(authority.substr(colon + 1).c_str()));
        return Request{host, port,
                       "GET " + path + " HTTP/1.1\r\nHost: " + authority + "\r\nAuthorization: " + authorization + "\r\nConnection: close\r\n\r\n"};
    }
}

#endif
