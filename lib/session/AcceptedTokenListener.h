#ifndef ACCEPTED_TOKEN_LISTENER_H
#define ACCEPTED_TOKEN_LISTENER_H

// Prévenu de ce qui arrive sur la connexion et décide du jeton accepté par le hub (US-FW-021 CA-12, constat 11) : l'ouverture d'une connexion,
// puis chaque `auth_success` reçu. Port étroit du gestionnaire de connexion, distinct de `TokenSentListener`.
class AcceptedTokenListener
{
public:
    virtual ~AcceptedTokenListener() = default;
    virtual void OnConnectionEstablished() = 0;
    virtual void OnAuthSuccess() = 0;
};

#endif
