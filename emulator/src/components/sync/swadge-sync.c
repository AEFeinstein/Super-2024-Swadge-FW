#include "swadge-sync.h"

#include "os_generic.h"

swadgeSemaphore_t swadgeSemaphoreCreate(void)
{
#ifdef SWADGE_SYNC_USE_MUTEX
    return OGCreateMutex();
#else
    return OGCreateSema();
#endif
}

void swadgeSemaphoreDelete(swadgeSemaphore_t handle)
{
#ifdef SWADGE_SYNC_USE_MUTEX
    OGDeleteMutex(handle);
#else
    OGDeleteSema(handle);
#endif
}

BaseType_t swadgeSemaphoreTake(swadgeSemaphore_t handle, TickType_t wait)
{
#ifdef SWADGE_SYNC_USE_MUTEX
    OGLockMutex(handle);
#else
    OGLockSema(handle);
#endif
    return 1;
}

BaseType_t swadgeSemaphoreGive(swadgeSemaphore_t handle)
{
#ifdef SWADGE_SYNC_USE_MUTEX
    OGUnlockMutex(handle);
#else
    OGUnlockSema(handle);
#endif
    return 1;
}
