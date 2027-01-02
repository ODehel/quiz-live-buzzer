#ifndef PINNED_HANDSHAKE_H
#define PINNED_HANDSHAKE_H

#include <cstdint>
#include <string>
#include "TlsPeer.h"

// Se connecte au hub dont le buzzer a reçu l'empreinte à l'appairage, et à lui seul (US-FW-025 CA-7, CA-8). Le certificat est contrôlé avant que l'appelant n'apprenne
// que la connexion est ouverte : sans `Accepted`, il n'a rien à qui envoyer identifiants ou jeton. Un certificat refusé ferme la connexion, sans autre essai ni repli.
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
