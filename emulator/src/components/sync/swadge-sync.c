#include "swadge-sync.h"

#include "os_generic.h"

swadgeSemaphore_t swadgeSemaphoreCreate(void)
{
    return OGCreateMutex();
}

swadgeSemaphore_t swadgeSemaphoreDelete(swadgeSemaphore_t handle)
{
    OGDeleteMutex(handle);
}

BaseType_t swadgeSemaphoreTake(swadgeSemaphore_t handle, TickType_t wait)
{
    OGLockMutex(handle);
    return 1;
}

BaseType_t swadgeSemaphoreGive(swadgeSemaphore_t handle)
{
    OGUnlockMutex(handle);
    return 1;
}
