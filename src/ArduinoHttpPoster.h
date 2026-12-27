#ifndef ARDUINO_HTTP_POSTER_H
#define ARDUINO_HTTP_POSTER_H

#include <string>
#include "HttpPoster.h"

// Le `POST` HTTPS du login, sur `PinnedTlsClient` : un hub au certificat différent est un hub injoignable (statut négatif), rien ne lui est envoyé (US-FW-025 CA-8).
// L'empreinte est lue à chaque appel : `setup()` la remplit après la construction des objets globaux.
class ArduinoHttpPoster : public HttpPoster
{
private:
    const std::string &hubFingerprint;

public:
    explicit ArduinoHttpPoster(const std::string &hubFingerprint) : hubFingerprint(hubFingerprint)
    {
    }

    HttpResponse PostJson(const std::string &url, const std::string &body) override;
};

#endif
