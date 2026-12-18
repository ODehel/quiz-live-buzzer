#ifndef TOKEN_SENT_LISTENER_H
#define TOKEN_SENT_LISTENER_H

#include <string>

// Le message qui porte un jeton : l'`auth` d'une ouverture ou l'`auth_refresh` d'un renouvellement. Le hub répond aux deux par un `auth_success`.
enum class TokenKind
{
    Auth,
    Refresh
};

// Prévenu du jeton qui part vers le hub, dans un `auth` ou un `auth_refresh` (US-FW-021 CA-12, constat 11). Port étroit du sender,
// distinct de `AcceptedTokenListener` (le gestionnaire de connexion n'envoie aucun jeton).
class TokenSentListener
{
public:
    virtual ~TokenSentListener() = default;
    virtual void OnTokenSent(const std::string &token, TokenKind kind) = 0;
};

#endif
