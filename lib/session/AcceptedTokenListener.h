#ifndef ACCEPTED_TOKEN_LISTENER_H
#define ACCEPTED_TOKEN_LISTENER_H

// Prévenu de ce qui arrive sur la connexion et décide du jeton accepté par le hub (US-FW-021 CA-12, constat 11) : l'ouverture d'une connexion,
// puis chaque `auth_success` reçu. Port étroit du gestionnaire de connexion, distinct de `TokenSentListener`.
// `OnAuthSuccess` rend vrai quand cet `auth_success` répond à un `auth_refresh` (US-FW-007 CA-6) : l'ordre des réponses n'est écrit que par celui qui suit les jetons.
class AcceptedTokenListener
{
public:
    virtual ~AcceptedTokenListener() = default;
    virtual void OnConnectionEstablished() = 0;
    virtual bool OnAuthSuccess() = 0;
};

#endif
