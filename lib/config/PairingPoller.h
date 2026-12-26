#ifndef PAIRING_POLLER_H
#define PAIRING_POLLER_H

// Un tour de l'appairage dans la tâche principale (US-FW-024 CA-11), appelé pendant les attentes de `setup()` et à chaque tour de `loop()`.
class PairingPoller
{
public:
    virtual ~PairingPoller() = default;
    virtual void Poll() = 0;
};

#endif
