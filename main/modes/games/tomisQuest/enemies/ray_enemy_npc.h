#pragma once

#include "mode_ray.h"

bool rayInitEnemyNpc(ray_t* ray, rayEnemy_t* e, rayMapCellType_t type, int32_t id);
bool rayEnemyNpcMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs);
