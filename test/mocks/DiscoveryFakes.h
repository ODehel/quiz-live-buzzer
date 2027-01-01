#ifndef DISCOVERY_FAKES_H
#define DISCOVERY_FAKES_H

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "DiscoverySocket.h"
#include "LoginFakes.h"

// La réponse du hub, à l'octet près (US-023 du hub).
const std::string HubAnswerText = R"({"service":"buzzolive-hub","port":3000})";

// Une demande diffusée : quand, quoi, vers quel port.
struct SentRequest
{
    unsigned long at;
    std::string content;
    uint16_t port;

    bool operator==(const SentRequest &other) const
    {
        return at == other.at && content == other.content && port == other.port;
    }
};

// La demande du buzzer, diffusée à l'instant donné (US-FW-023 CA-1).
inline SentRequest RequestAt(unsigned long at)
{
    return {at, "BUZZOLIVE?HUB", 47000};
}

// La socket de la recherche, sur l'horloge du test : un paquet programmé est lu une fois son instant passé, dans l'ordre. Rien ne part ni n'arrive socket fermée.
class FakeDiscoverySocket : public DiscoverySocket
{
private:
    FakeClock &clock;
    std::vector<std::pair<unsigned long, Datagram>> scheduled;

public:
    bool isOpen = false;
    int openCount = 0;
    int closeCount = 0;
    std::vector<SentRequest> sent;

    explicit FakeDiscoverySocket(FakeClock &clock) : clock(clock)
    {
    }

    void Schedule(unsigned long at, const std::string &content, const std::string &sourceAddress)
    {
        scheduled.push_back({at, {content, sourceAddress}});
    }

    void Open() override
    {
        isOpen = true;
        ++openCount;
    }

    void Broadcast(const std::string &content, uint16_t port) override
    {
        if (isOpen)
            sent.push_back({clock.NowMilliseconds(), content, port});
    }

    std::optional<Datagram> Receive() override
    {
        if (!isOpen || scheduled.empty() || scheduled.front().first > clock.NowMilliseconds())
            return std::nullopt;
        const Datagram datagram = scheduled.front().second;
        scheduled.erase(scheduled.begin());
        return datagram;
    }

    void Close() override
    {
        ++closeCount;
        isOpen = false;
    }
};

#endif
