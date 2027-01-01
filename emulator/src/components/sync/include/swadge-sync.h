#pragma once

#include "os_generic.h"
#include "esp_timer.h"

#define SWADGE_SYNC_USE_MUTEX

#ifdef SWADGE_SYNC_USE_MUTEX
typedef og_mutex_t swadgeSemaphore_t;
#else
typedef og_sema_t swadgeSemaphore_t;
#endif

typedef long int BaseType_t;

#define swadgeSemaphoreTRUE true
#define swadgeSemaphoreFALSE false

swadgeSemaphore_t swadgeSemaphoreCreate(void);
void swadgeSemaphoreDelete(swadgeSemaphore_t handle);
BaseType_t swadgeSemaphoreTake(swadgeSemaphore_t handle, TickType_t wait);
BaseType_t swadgeSemaphoreGive(swadgeSemaphore_t handle);
