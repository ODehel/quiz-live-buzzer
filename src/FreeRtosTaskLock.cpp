#include "FreeRtosTaskLock.h"

FreeRtosTaskLock::FreeRtosTaskLock() : mutex(xSemaphoreCreateMutexStatic(&storage))
{
}

void FreeRtosTaskLock::lock()
{
    xSemaphoreTake(mutex, portMAX_DELAY);
}

void FreeRtosTaskLock::unlock()
{
    xSemaphoreGive(mutex);
}
