#ifndef TOKEN_UPDATER_H
#define TOKEN_UPDATER_H

#include <string>

// Reçoit le token du login du démarrage : c'est celui du premier `auth`, envoyé sans second login (US-FW-005 CA-9).
class TokenUpdater
{
public:
    virtual ~TokenUpdater() = default;
    virtual void UpdateToken(const std::string &token) = 0;
};

#endif
