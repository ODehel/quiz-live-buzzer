#ifndef TASK_LOCK_H
#define TASK_LOCK_H

// Un verrou entre deux tâches (un mutex FreeRTOS en production, US-FW-024 tranche 5) : aucune tâche n'entre tant que l'autre le tient.
// `lock` et `unlock` en minuscules : ce sont les noms de l'exigence « BasicLockable » de la bibliothèque standard, que `std::lock_guard` appelle.
class TaskLock
{
public:
    virtual ~TaskLock() = default;
    virtual void lock() = 0;
    virtual void unlock() = 0;
};

#endif
