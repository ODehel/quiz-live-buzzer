#ifndef HUB_LOCATION_H
#define HUB_LOCATION_H

#include <mutex>
#include "HubAddress.h"
#include "TaskLock.h"

// Où est le hub en ce moment (US-FW-023 CA-6, CA-8) : trouvé au démarrage, changé par `loop()` s'il revient ailleurs après une coupure.
// Sous verrou : la tâche du login (`TaskAsyncLogin`) lit l'adresse pendant que `loop()` peut l'écrire.
class HubLocation
{
private:
    TaskLock &taskLock;
    HubAddress hub;

public:
    explicit HubLocation(TaskLock &taskLock) : taskLock(taskLock)
    {
    }

    void Set(const HubAddress &newHub)
    {
        const std::lock_guard<TaskLock> guard(taskLock);
        hub = newHub;
    }

    // Vrai si `hub` n'est ni l'adresse ni le port connus : la règle « une réponse venue d'ailleurs », écrite une fois pour la coupure (CA-8) et le login (CA-9).
    bool IsElsewhere(const HubAddress &other) const
    {
        return !(other == Get());
    }

    HubAddress Get() const
    {
        const std::lock_guard<TaskLock> guard(taskLock);
        return hub;
    }
};

#endif
