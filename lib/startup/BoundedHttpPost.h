#ifndef BOUNDED_HTTP_POST_H
#define BOUNDED_HTTP_POST_H

#include <cstdint>
#include <optional>
#include <string>
#include "Clock.h"
#include "HttpConnection.h"
#include "HttpPoster.h"
#include "HttpResponseReader.h"
#include "HttpsUrl.h"
#include "Sleeper.h"

namespace BoundedHttpPost
{
    constexpr unsigned long PollPeriodMilliseconds = 10;

    inline std::string RequestText(const HttpsUrl &target, const std::string &body)
    {
        return "POST " + target.path + " HTTP/1.1\r\nHost: " + target.authority + "\r\nContent-Type: application/json\r\nContent-Length: " + std::to_string(body.size()) +
               "\r\nConnection: close\r\n\r\n" + body;
    }

    inline HttpResponse Send(HttpConnection &connection, const std::string &url, const std::string &body, Clock &clock, Sleeper &sleeper, unsigned long timeoutMilliseconds)
    {
        const unsigned long startedAt = clock.NowMilliseconds();
        const std::optional<HttpsUrl> target = HttpsUrl::Parse(url);
        const auto timeIsUp = [&clock, startedAt, timeoutMilliseconds]
        { return clock.NowMilliseconds() - startedAt >= timeoutMilliseconds; };
        const HttpResponse failed{HttpResponseReader::failedStatus, ""};

        if (!connection.Open(target->host, target->port, timeoutMilliseconds) || timeIsUp())
            return failed;
        connection.Write(RequestText(*target, body));

        HttpResponseReader reader;
        std::string received;
        while (!reader.IsEnded())
        {
            if (timeIsUp())
                return failed;
            uint8_t bytes[256];
            const size_t count = connection.Read(bytes, sizeof(bytes));
            received.append(reinterpret_cast<const char *>(bytes), reader.Receive(bytes, count));
            if (count == 0)
                sleeper.Sleep(PollPeriodMilliseconds);
        }
        return HttpResponse{*reader.Status(), received};
    }
}

#endif
