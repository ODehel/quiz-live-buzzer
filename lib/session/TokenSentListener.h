#ifndef TOKEN_SENT_LISTENER_H
#define TOKEN_SENT_LISTENER_H

#include <string>

// Prévenu du jeton qui part vers le hub, dans un `auth` ou un `auth_refresh` (US-FW-021 CA-12, constat 11). Port étroit du sender,
// distinct de `AcceptedTokenListener` (le gestionnaire de connexion n'envoie aucun jeton).
class TokenSentListener
{
public:
    virtual ~TokenSentListener() = default;
    virtual void OnTokenSent(const std::string &token) = 0;
};

#endif
