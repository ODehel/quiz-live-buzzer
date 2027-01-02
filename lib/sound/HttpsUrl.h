#ifndef HTTPS_URL_H
#define HTTPS_URL_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include "DecimalNumber.h"

// L'`url` d'une ressource du hub, découpée pour s'y connecter : `https://hôte[:port][/chemin]`, port 443 et chemin `/` par défaut.
struct HttpsUrl
{
    std::string host;
    uint16_t port = 0;
    std::string authority; // `hôte[:port]` tel qu'écrit, pour l'en-tête `Host`
    std::string path;

private:
    // Le seul schéma lu, en minuscules : le hub ne parle plus que TLS, ni jeton ni identifiants ne partent jamais en clair (US-FW-025 CA-1, CA-3).
    static constexpr const char *httpsPrefix = "https://";
    static constexpr size_t httpsPrefixLength = 8;
    static constexpr uint16_t defaultPort = 443;
    static constexpr size_t maxPortDigits = 5;
    static constexpr unsigned long maxPort = 65535;

    // Le port écrit dans l'`url` : de 1 à 65535, cinq chiffres au plus ; rien sinon.
    static std::optional<uint16_t> PortOf(const std::string &digits)
    {
        const std::optional<unsigned long> port = DecimalNumber::Of(digits, maxPortDigits);
        if (!port || *port < 1 || *port > maxPort)
            return std::nullopt;
        return static_cast<uint16_t>(*port);
    }

public:
    // Rien pour toute autre `url` (http, autre schéma, hôte vide, port illisible).
    static std::optional<HttpsUrl> Parse(const std::string &url)
    {
        if (url.compare(0, httpsPrefixLength, httpsPrefix) != 0)
            return std::nullopt;
        const std::string afterScheme = url.substr(httpsPrefixLength);
        const size_t slash = afterScheme.find('/');
        const std::string authority = afterScheme.substr(0, slash);
        const size_t colon = authority.find(':');
        const std::string host = authority.substr(0, colon);
        const std::optional<uint16_t> port = colon == std::string::npos ? defaultPort : PortOf(authority.substr(colon + 1));
        if (host.empty() || !port)
            return std::nullopt;
        HttpsUrl parsed;
        parsed.host = host;
        parsed.port = *port;
        parsed.authority = authority;
        parsed.path = slash == std::string::npos ? "/" : afterScheme.substr(slash);
        return parsed;
    }
};

#endif
