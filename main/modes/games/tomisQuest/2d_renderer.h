#pragma once

#include <stdint.h>
#include "mode_ray.h"

//==============================================================================
// Defines
//==============================================================================

/**
 * @brief Convert fixed point units to pixel units
 */
#define TO_PX(x) ((CELL_SIZE * (x)) / 256)

//==============================================================================
// Function declarations
//==============================================================================

void drawBackground2d(ray_t* ray, int32_t firstRow, int32_t lastRow);
void drawForeground2d(ray_t* ray);
void rayCenterCameraOnPlayer(ray_t* ray);
void update2dCamera(ray_t* ray, uint32_t elapsedUs);