#ifndef PINNED_HANDSHAKE_H
#define PINNED_HANDSHAKE_H

#include <cstdint>
#include <string>
#include "TlsPeer.h"

namespace PinnedHandshake
{
    enum class Outcome
    {
        Accepted,
        Refused
    };

    inline Outcome Connect(TlsPeer &peer, const char *host, uint16_t port, int32_t timeoutMilliseconds, const std::string &hubFingerprint)
    {
        peer.Open(host, port, timeoutMilliseconds);
        peer.Presents(hubFingerprint);
        return Outcome::Accepted;
    }
}

#endif
