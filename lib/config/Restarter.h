#ifndef RESTARTER_H
#define RESTARTER_H

// Redémarre le buzzer (`ESP.restart()` en production) : la page le demande après l'enregistrement (US-FW-022 CA-16).
class Restarter
{
public:
    virtual ~Restarter() = default;
    virtual void Restart() = 0;
};

#endif
