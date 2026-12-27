#ifndef RESTARTER_H
#define RESTARTER_H

// Redémarre le buzzer (`ESP.restart()` en production) , après l'enregistrement d'une configuration (US-FW-024 CA-4).
class Restarter
{
public:
    virtual ~Restarter() = default;
    virtual void Restart() = 0;
};

#endif
