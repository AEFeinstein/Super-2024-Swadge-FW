#ifndef _RAY_PLAYER_H_
#define _RAY_PLAYER_H_

#include "mode_ray.h"

bool initializePlayer(ray_t* ray);
void rayPlayerCheckButtons(ray_t* ray, uint32_t elapsedUs);
void rayPlayerCheckTouch(ray_t* ray, uint32_t elapsesUs);
void rayPlayerMove(ray_t* ray, uint32_t elapsedUs);
void rayPlayerRunTimers(ray_t* ray, uint32_t elapsedUs);
void rayPlayerAnimate(ray_t* ray, uint32_t elapsedUs);
void rayPlayerTouchItem(ray_t* ray, rayObjCommon_t* item, int32_t mapId);
void raySaveGame(ray_t* ray);
bool rayPlayerDecrementHealth(ray_t* ray, int32_t health);
line_t rayGetSwordLineSegment(ray_t* ray);
int32_t rayGetEightWayAngle(q24_8 x, q24_8 y);
void rayFromEightWayAngle(int32_t angle, q24_8* x, q24_8* y);
bool rayPlayerIsJumping(ray_t* ray);
bool rayPlayerIsHittable(ray_t* ray);
int32_t rayPlayerIsShielding(ray_t* ray);
rectangle_t rayGetPlayerBB(ray_t* ray);
void checkPlayerEnemyStandardCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial, rectangle_t player,
                                       q24_8* deltaX, q24_8* deltaY);

#endif