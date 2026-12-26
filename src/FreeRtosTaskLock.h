#ifndef FREE_RTOS_TASK_LOCK_H
#define FREE_RTOS_TASK_LOCK_H

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "TaskLock.h"

// Un mutex FreeRTOS en mémoire statique : sa création ne peut pas échouer (US-FW-024 CA-11). Non copiable : le mutex vit dans l'objet.
class FreeRtosTaskLock : public TaskLock
{
private:
    StaticSemaphore_t storage{};
    SemaphoreHandle_t mutex;

public:
    FreeRtosTaskLock();
    FreeRtosTaskLock(const FreeRtosTaskLock &) = delete;
    FreeRtosTaskLock &operator=(const FreeRtosTaskLock &) = delete;
    void lock() override;
    void unlock() override;
};

#endif
