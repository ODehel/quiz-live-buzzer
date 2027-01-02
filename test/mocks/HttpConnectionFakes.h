#ifndef HTTP_CONNECTION_FAKES_H
#define HTTP_CONNECTION_FAKES_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include "HttpConnection.h"
#include "LoginFakes.h"

// Un hub sur l'horloge du test : la connexion prend `openingTakes`, chaque morceau de la réponse arrive à son instant, et la connexion se ferme à `closesAt`.
class FakeHttpConnection : public HttpConnection
{
private:
    // Bien plus de tours qu'aucun test n'en demande : au-delà, l'appelant n'abandonnera jamais.
    static constexpr int endlessReads = 100000;

    FakeClock &clock;
    int reads = 0;

    std::string Arrived()
    {
        std::string arrived;
        for (const Piece &piece : answer)
            if (clock.NowMilliseconds() >= piece.at)
                arrived += piece.bytes;
        return arrived;
    }

public:
    struct Piece
    {
        unsigned long at;
        std::string bytes;
    };

    bool reachable = true;
    bool writable = true;
    unsigned long openingTakes = 0;
    std::vector<Piece> answer;
    std::optional<unsigned long> closesAt;

    std::string host;
    uint16_t port = 0;
    unsigned long openingTimeout = 0;
    std::string sent;
    size_t readBytes = 0;

    explicit FakeHttpConnection(FakeClock &clock) : clock(clock)
    {
    }

    bool Open(const std::string &openedHost, uint16_t openedPort, unsigned long timeoutMilliseconds) override
    {
        host = openedHost;
        port = openedPort;
        openingTimeout = timeoutMilliseconds;
        clock.Advance(openingTakes);
        return reachable;
    }

    bool Write(const std::string &text) override
    {
        sent += text;
        return writable;
    }

    size_t Read(uint8_t *bytes, size_t capacity) override
    {
        if (++reads > endlessReads)
            throw std::runtime_error("the login never gives up");
        const std::string unread = Arrived().substr(readBytes);
        const size_t count = std::min(capacity, unread.size());
        std::copy_n(unread.begin(), count, bytes);
        readBytes += count;
        return count;
    }

    bool IsOpen() override
    {
        return !closesAt || clock.NowMilliseconds() < *closesAt || readBytes < Arrived().size();
    }
};

#endif
