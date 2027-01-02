#ifndef BOUNDED_HTTP_POST_H
#define BOUNDED_HTTP_POST_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include "Clock.h"
#include "HttpConnection.h"
#include "HttpPoster.h"
#include "HttpResponseReader.h"
#include "HttpsUrl.h"
#include "Sleeper.h"

// Un `POST` JSON bloquant au temps compté en tout, de la connexion au dernier octet de la réponse (US-FW-005 CA-8). Le délai ne repart pas à chaque octet reçu,
// contrairement à celui de `HTTPClient`, qui attendait en plus sans limite la fin d'un corps interrompu.
// Rien n'est gardé d'un appel à l'autre : deux logins, dont un abandonné, peuvent être en vol en même temps.
namespace BoundedHttpPost
{
    constexpr unsigned long PollPeriodMilliseconds = 10;
    constexpr size_t MaxBodyBytes = 2048; // une réponse de login tient en quelques centaines d'octets

    inline std::string RequestText(const HttpsUrl &target, const std::string &body)
    {
        return "POST " + target.path + " HTTP/1.1\r\nHost: " + target.authority + "\r\nContent-Type: application/json\r\nContent-Length: " + std::to_string(body.size()) +
               "\r\nConnection: close\r\n\r\n" + body;
    }

    // Statut négatif (`HttpResponseReader::failedStatus`) : hub injoignable, réponse illisible, incomplète ou trop longue, temps écoulé. Une connexion qui a pris tout le temps n'envoie rien.
    inline HttpResponse Send(HttpConnection &connection, const std::string &url, const std::string &body, Clock &clock, Sleeper &sleeper, unsigned long timeoutMilliseconds)
    {
        const unsigned long startedAt = clock.NowMilliseconds();
        const auto timeIsUp = [&clock, startedAt, timeoutMilliseconds]
        { return clock.NowMilliseconds() - startedAt >= timeoutMilliseconds; };
        const HttpResponse failed{HttpResponseReader::failedStatus, ""};

        const std::optional<HttpsUrl> target = HttpsUrl::Parse(url);
        if (!target || !connection.Open(target->host, target->port, timeoutMilliseconds) || timeIsUp() || !connection.Write(RequestText(*target, body)))
            return failed;

        HttpResponseReader reader;
        std::string received;
        while (!reader.IsEnded())
        {
            if (timeIsUp())
                return failed;
            uint8_t bytes[256];
            const size_t count = connection.Read(bytes, sizeof(bytes));
            received.append(reinterpret_cast<const char *>(bytes), reader.Receive(bytes, count));
            if (count == 0 && !connection.IsOpen())
                reader.OnConnectionClosed();
            else if (count == 0)
                sleeper.Sleep(PollPeriodMilliseconds);
            if (reader.Status() == HttpResponseReader::failedStatus || received.size() > MaxBodyBytes)
                return failed;
        }
        return reader.IsComplete() ? HttpResponse{*reader.Status(), received} : failed;
    }
}

#endif
