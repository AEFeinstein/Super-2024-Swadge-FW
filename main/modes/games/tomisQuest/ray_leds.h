#pragma once

#include "mode_ray.h"

void raySetLedAnim(ray_t* ray, rayLedAnim_t anim);
void enableLowHealthLeds(ray_t* ray, bool on);
void rayAnimateLeds(ray_t* ray, uint32_t elapsedUs);
