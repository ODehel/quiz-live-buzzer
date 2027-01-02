#ifndef ARDUINO_HTTP_POSTER_H
#define ARDUINO_HTTP_POSTER_H

#include <string>
#include "Clock.h"
#include "HttpPoster.h"
#include "Sleeper.h"

// Le `POST` HTTPS du login, sur `PinnedTlsClient` : un hub au certificat différent est un hub injoignable (statut négatif), rien ne lui est envoyé (US-FW-025 CA-8).
// Borné en tout à `timeoutMilliseconds` (`BoundedHttpPost`), sauf une connexion ou un envoi déjà commencé, que le framework ne laisse pas couper : environ 10 s au pire. Une connexion trop longue n'envoie rien.
// L'empreinte est lue à chaque appel : `setup()` la remplit après la construction des objets globaux.
class ArduinoHttpPoster : public HttpPoster
{
private:
    const std::string &hubFingerprint;
    Clock &clock;
    Sleeper &sleeper;
    const unsigned long timeoutMilliseconds;

public:
    ArduinoHttpPoster(const std::string &hubFingerprint, Clock &clock, Sleeper &sleeper, unsigned long timeoutMilliseconds)
        : hubFingerprint(hubFingerprint), clock(clock), sleeper(sleeper), timeoutMilliseconds(timeoutMilliseconds)
    {
    }

    HttpResponse PostJson(const std::string &url, const std::string &body) override;
};

#endif
