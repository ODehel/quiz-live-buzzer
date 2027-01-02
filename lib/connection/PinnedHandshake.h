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
        Refused,
        Unreachable
    };

    inline Outcome Connect(TlsPeer &peer, const char *host, uint16_t port, int32_t timeoutMilliseconds, const std::string &hubFingerprint)
    {
        if (!peer.Open(host, port, timeoutMilliseconds))
            return Outcome::Unreachable;
        if (!peer.Presents(hubFingerprint))
        {
            peer.Close();
            return Outcome::Refused;
        }
        return Outcome::Accepted;
    }
}

#endif
