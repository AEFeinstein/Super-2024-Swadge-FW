#ifndef _RAY_MAP_H_
#define _RAY_MAP_H_

#include "mode_ray.h"

void loadRayMap(int32_t mapId, ray_t* ray, q24_8* pStartX, q24_8* pStartY, bool spiRam);
void freeRayMap(rayMap_t* map);
bool isPassableCell(rayMapCell_t* cell, bool isEnemy);
void markTileVisited(rayMap_t* map, int16_t x, int16_t y);
void markScreenVisited(ray_t* ray);
void rayCreateCommonObj(ray_t* ray, rayMapCellType_t type, int32_t id, q24_8 x, q24_8 y);
void raySwapMapBgm(ray_t* ray, cnfsFileIdx_t file);
void rayPlayMapBgm(ray_t* ray);

#endif