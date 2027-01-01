#pragma once

#include "os_generic.h"

typedef og_mutex_t swadgeSemaphore_t;
typedef long int BaseType_t;
typedef long int TickType_t;

#define swadgeSemaphoreTRUE true
#define swadgeSemaphoreFALSE false

swadgeSemaphore_t swadgeSemaphoreCreate(void);
swadgeSemaphore_t swadgeSemaphoreDelete(swadgeSemaphore_t handle);
BaseType_t swadgeSemaphoreTake(swadgeSemaphore_t handle, TickType_t wait);
BaseType_t swadgeSemaphoreGive(swadgeSemaphore_t handle);
