#ifndef ACCEPTED_TOKEN_TRACKER_H
#define ACCEPTED_TOKEN_TRACKER_H

#include <deque>
#include <string>
#include "CurrentTokenReader.h"
#include "TokenSentListener.h"
#include "AcceptedTokenListener.h"

// Le jeton courant du buzzer : le dernier accepté par le hub (US-FW-021 CA-12, constat 11), celui dont l'`auth` ou l'`auth_refresh` a reçu
// son `auth_success`. Un jeton envoyé attend sa réponse ; le hub répond dans l'ordre d'envoi (le compteur `pendingAuthRefreshReplies` de
// `ConnectionEventHandler` le suppose aussi, US-FW-007 CA-6) : chaque `auth_success` accepte le plus ancien jeton en attente.
// Rien d'accepté avant le premier `auth_success` : chaîne vide. Alimenté par `TokenSessionMessageSender` (jeton envoyé) et `ConnectionEventHandler` (ouverture, `auth_success`), par deux ports étroits (décision #180) ; aucun lecteur réel ne le lit encore.
class AcceptedTokenTracker : public CurrentTokenReader, public TokenSentListener, public AcceptedTokenListener
{
private:
    std::deque<std::string> tokensWaitingForTheirReply;
    std::string acceptedToken;

public:
    // Une connexion s'ouvre : la réponse d'une connexion fermée ne viendra jamais. Le jeton accepté reste le jeton courant.
    void OnConnectionEstablished() override
    {
        tokensWaitingForTheirReply.clear();
    }

    // Un `auth` ou un `auth_refresh` part avec ce jeton.
    void OnTokenSent(const std::string &token) override
    {
        tokensWaitingForTheirReply.push_back(token);
    }

    // Un `auth_success` arrive. Sans jeton en attente (réponse que rien n'a demandée), le jeton courant ne change pas.
    void OnAuthSuccess() override
    {
        if (tokensWaitingForTheirReply.empty())
            return;
        acceptedToken = tokensWaitingForTheirReply.front();
        tokensWaitingForTheirReply.pop_front();
    }

    std::string CurrentToken() const override
    {
        return acceptedToken;
    }
};

#endif
