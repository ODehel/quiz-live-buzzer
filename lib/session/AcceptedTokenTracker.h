#ifndef ACCEPTED_TOKEN_TRACKER_H
#define ACCEPTED_TOKEN_TRACKER_H

#include <deque>
#include <mutex>
#include <string>
#include "CurrentTokenReader.h"
#include "TokenSentListener.h"
#include "AcceptedTokenListener.h"

// Le jeton courant du buzzer : le dernier accepté par le hub (US-FW-021 CA-12, constat 11), celui dont l'`auth` ou l'`auth_refresh` a reçu
// son `auth_success`. Un jeton envoyé attend sa réponse ; le hub répond dans l'ordre d'envoi : chaque `auth_success` accepte le plus ancien jeton
// en attente, et dit si c'était celui d'un `auth_refresh` (US-FW-007 CA-6 : le gestionnaire de connexion n'a pas de compteur à lui).
// Rien d'accepté avant le premier `auth_success` : chaîne vide. Alimenté par `TokenSessionMessageSender` (jeton envoyé) et `ConnectionEventHandler` (ouverture, `auth_success`), par deux ports étroits (décision #180) ; le gestionnaire de connexion lit la réponse à un `auth_refresh` ; le jeton courant n'est lu que par le lecteur de jingle.
// Il est lu depuis la tâche du son et remplacé depuis `loop()` : lui seul est protégé, le reste ne sert qu'à `loop()`.
class AcceptedTokenTracker : public CurrentTokenReader, public TokenSentListener, public AcceptedTokenListener
{
private:
    struct SentToken
    {
        std::string token;
        TokenKind kind;
    };

    std::deque<SentToken> tokensWaitingForTheirReply;
    std::string acceptedToken;
    mutable std::mutex acceptedTokenAccess;

public:
    // Une connexion s'ouvre : la réponse d'une connexion fermée ne viendra jamais. Le jeton accepté reste le jeton courant.
    void OnConnectionEstablished() override
    {
        tokensWaitingForTheirReply.clear();
    }

    // Un `auth` ou un `auth_refresh` part avec ce jeton.
    void OnTokenSent(const std::string &token, TokenKind kind) override
    {
        tokensWaitingForTheirReply.push_back({token, kind});
    }

    // Un `auth_success` arrive. Sans jeton en attente (réponse que rien n'a demandée), le jeton courant ne change pas et ce n'est la réponse d'aucun `auth_refresh`.
    bool OnAuthSuccess() override
    {
        if (tokensWaitingForTheirReply.empty())
            return false;
        const SentToken answered = tokensWaitingForTheirReply.front();
        tokensWaitingForTheirReply.pop_front();
        {
            const std::lock_guard<std::mutex> lock{acceptedTokenAccess};
            acceptedToken = answered.token;
        }
        return answered.kind == TokenKind::Refresh;
    }

    std::string CurrentToken() const override
    {
        const std::lock_guard<std::mutex> lock{acceptedTokenAccess};
        return acceptedToken;
    }
};

#endif
