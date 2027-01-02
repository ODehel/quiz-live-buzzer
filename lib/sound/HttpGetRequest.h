#ifndef HTTP_GET_REQUEST_H
#define HTTP_GET_REQUEST_H

#include <cstdint>
#include <optional>
#include <string>
#include "HttpsUrl.h"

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

    // Le GET de `url` avec l'en-tête `Authorization: <authorization>` ; rien pour une `url` que `HttpsUrl` ne lit pas.
    inline std::optional<Request> For(const std::string &url, const std::string &authorization)
    {
        const std::optional<HttpsUrl> target = HttpsUrl::Parse(url);
        if (!target)
            return std::nullopt;
        return Request{target->host, target->port,
                       "GET " + target->path + " HTTP/1.1\r\nHost: " + target->authority + "\r\nAuthorization: " + authorization + "\r\nConnection: close\r\n\r\n"};
    }
}

#endif
