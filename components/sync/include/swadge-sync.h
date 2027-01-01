#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

typedef SemaphoreHandle_t swadgeSemaphore_t;

#define swadgeSemaphoreTRUE pdTRUE
#define swadgeSemaphoreFALSE pdFALSE

#define swadgeSemaphoreCreate xSemaphoreCreateRecursiveMutex
#define swadgeSemaphoreDelete vSemaphoreDelete
#define swadgeSemaphoreTake xSemaphoreTakeRecursive
#define swadgeSemaphoreGive xSemaphoreGiveRecursive
