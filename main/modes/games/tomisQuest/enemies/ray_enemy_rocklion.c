//==============================================================================
// Includes
//==============================================================================

#include "ray_enemy.h"
#include "ray_enemy_rocklion.h"

//==============================================================================
// Enums
//==============================================================================

typedef enum
{
    TQ_EN_ROCKLION_ST_WALKING,
    TQ_EN_ROCKLION_ST_CHARGING,
    TQ_EN_ROCKLION_ST_ATTACKING,
    TQ_EN_ROCKLION_ST_STUNNED,
    TQ_EN_ROCKLION_ST_BUMPED
} rocklionStateIndex_t;

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    rocklionStateIndex_t state;
    int32_t stateTimer;
    int32_t stateCounter;
    vec_q24_8 dir; ///< The direction the rocklion is facing
    vec_q24_8 vel; ///< The direction the rocklion got bumped
    q24_8 speed;
    wsg_t* sprites[4];
    int32_t animTimer;
    int8_t spriteIdx;
} rocklionState_t;

//==============================================================================
// Function Declarations
//==============================================================================

static bool rayEnemyRocklionMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs);
static void rayEnemyRocklionCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t player, q24_8* deltaX,
                                              q24_8* deltaY);
static void rayEnemyRocklionGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet);
static void rayEnemyRocklionPickDirection(ray_t* ray, rayEnemy_t* enemy);
static void rayEnemyRocklionAnimateWalking(ray_t* ray, rayEnemy_t* enemy);
static void rayEnemyRocklionShoot(ray_t* ray, rayEnemy_t* enemy);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Initialize a rocklion
 *
 * @param ray The whole game state
 * @param e The rocklion to initialize
 */
void rayInitEnemyRocklion(ray_t* ray, rayEnemy_t* e)
{
    // Rocklion has 3hp to not die
    e->health = 3;

    // Allocate state for this enemy
    e->state         = heap_caps_calloc(1, sizeof(rocklionState_t), MALLOC_CAP_8BIT);
    rocklionState_t* ns = e->state;

    // Load bullet textures
    loadTexture(ray, OBJ_BULLET_SHIELD_0_WSG, OBJ_BULLET_SHIELD_0);
    loadTexture(ray, OBJ_BULLET_SHIELD_1_WSG, OBJ_BULLET_SHIELD_1);
    loadTexture(ray, OBJ_BULLET_SHIELD_2_WSG, OBJ_BULLET_SHIELD_2);
    loadTexture(ray, OBJ_BULLET_SHIELD_3_WSG, OBJ_BULLET_SHIELD_3);

    // Load enemy textures
    ns->sprites[0] = loadTexture(ray, OBJ_ENEMY_ROCKLION_000_WSG, OBJ_ENEMY_ROCKLION);
    ns->sprites[1] = loadTexture(ray, OBJ_ENEMY_ROCKLION_001_WSG, EMPTY);
    ns->sprites[2] = loadTexture(ray, OBJ_ENEMY_ROCKLION_002_WSG, EMPTY);
    ns->sprites[3] = loadTexture(ray, OBJ_ENEMY_ROCKLION_003_WSG, EMPTY);

    // Start as a not box
    ns->spriteIdx = 0;
    e->c.sprite   = ns->sprites[ns->spriteIdx];
    e->portrait   = ns->sprites[0];

    ns->state      = TQ_EN_ROCKLION_ST_WALKING;
    ns->stateTimer = 500000;
    ns->stateCounter = 0;

    rayEnemyRocklionPickDirection(ray, e);
    ns->speed = TO_FX_FRAC(1, 6);
    ns->vel = fpvMulSc(ns->dir, ns->speed);

    // Set function pointers
    e->mainFn           = rayEnemyRocklionMain;
    e->collisionFn      = rayEnemyRocklionCheckPlayerCollision;
    e->getShotFn        = rayEnemyRocklionGetShot;
    e->dropAfterDeathFn = rayEnemyStandardItemDrop;

}

/**
 * @brief Pick a new direction for the rocklion to travel, adjusting direction and sprite rotation
 *
 * @param enemy The rocklion which is picking a new direction to travel
 */
static void rayEnemyRocklionPickDirection(ray_t* ray, rayEnemy_t* enemy)
{
    rocklionState_t* state = enemy->state;

    // Find the direction from the rocklion to the player
    state->dir.x = ray->p.posX - enemy->c.posX;
    state->dir.y = ray->p.posY - enemy->c.posY;
    fastNormVec(&state->dir.x, &state->dir.y);
}

void rayEnemyRocklionAnimateWalking(ray_t* ray, rayEnemy_t* enemy)
{
    rocklionState_t* state = enemy->state;
    
    enemy->c.spriteRotation = 0;

    if( ABS(state->vel.x) > ABS(state->vel.y) )
    {
        state->spriteIdx = state->spriteIdx = (state->spriteIdx+1 & 0b1);
        enemy->c.sprite  = state->sprites[state->spriteIdx];
        enemy->c.spriteMirrored = (state->vel.x > 0);
    }
    else if (state->vel.y < 0)
    {
        state->spriteIdx = 3;
        enemy->c.sprite  = state->sprites[state->spriteIdx];
        enemy->c.spriteMirrored = !enemy->c.spriteMirrored;
    }
    else if (state->vel.y > 0)
    {
        state->spriteIdx = 2;
        enemy->c.sprite  = state->sprites[state->spriteIdx];
        enemy->c.spriteMirrored = !enemy->c.spriteMirrored;
    }
}

void rayEnemyRocklionShoot(ray_t* ray, rayEnemy_t* enemy)
{
    rocklionState_t* state = enemy->state;
    
    // Use the direction the sprite is facing
    vec_q24_8 shotDir;
    shotDir.x = 0;
    shotDir.y = 0;

    switch(state->spriteIdx)
    {
        case 0:
        case 1:
        default:
            shotDir.x  = (enemy->c.spriteMirrored) ? TO_FX_FRAC(3, 8) : -TO_FX_FRAC(3, 8);
            break;
        case 2:
            shotDir.y  = TO_FX_FRAC(5, 8);
            break;
        case 3:
            shotDir.y  = -TO_FX_FRAC(5, 8);
            break;
    }

    // Spread shots
    vec_t v =    {.x = shotDir.x, .y = shotDir.y};
    vec_t rv     = rotateVec2d(v, -20 + (esp_random() % 40));
    shotDir.x = rv.x;
    shotDir.y = rv.y;

    // Shoot a bullet
    rayCreateBullet(ray,                                      //
                    OBJ_BULLET_SHIELD_0 + (esp_random() % 4), // Type
                    enemy->c.posX, enemy->c.posY,             // Position
                    shotDir.x, shotDir.y,             // Velocity
                    0, 0,                                     // Acceleration
                    -1, false);
}

/**
 * @brief Main loop for the Rocklion enemy. Handles movement logic.
 *
 * @param ray The whole game state
 * @param enemy The Rocklion enemy
 * @param elapsedUs The time since this function was last called
 * @return true if this enemy is dead (after any death animations), false if it is alive
 */
bool rayEnemyRocklionMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs)
{
    // Return if dead for cleanup
    if (enemy->health <= 0)
    {
        return true;
    }

    // Casted pointer for convenience
    rocklionState_t* state = enemy->state;

    switch (state->state)
    {
        case TQ_EN_ROCKLION_ST_WALKING:
        default:
        {
            state->stateTimer -= elapsedUs;
            if (state->stateTimer < 0)
            {
                state->stateCounter++;

                //if(state->stateCounter & 0b1)
                {
                    rayEnemyRocklionPickDirection(ray, enemy);
                    state->vel = fpvMulSc(state->dir, state->speed);     
                }

                if(state->stateCounter >= 20)
                {
                    state->state      = TQ_EN_ROCKLION_ST_CHARGING;
                    state->stateTimer = 1000000;
                    state->stateCounter = 0;
                    break;
                }
                
                state->stateTimer = 250000;
            }

            RUN_TIMER_EVERY(state->animTimer, 250000, elapsedUs, {
                rayEnemyRocklionAnimateWalking(ray, enemy);
            });

            rectangle_t proximityBox = {
                .pos = {
                    .x = enemy->c.posX + state->vel.x - TO_FX(2),
                    .y = enemy->c.posY + state->vel.y - TO_FX(2),
                },
                .width  = TO_FX(4),
                .height = TO_FX(4),
            };

            if (rectRectIntersection(rayGetPlayerBB(ray), proximityBox, NULL))
            {
                state->state      = TQ_EN_ROCKLION_ST_CHARGING;
                state->stateTimer = 1000000;
                state->stateCounter = 0;
                break;
            }

            break;
        }
        case TQ_EN_ROCKLION_ST_CHARGING:
        {
            state->vel.x            = 0;
            state->vel.y            = 0;
            state->speed            = 0;
            
            state->stateTimer -= elapsedUs;
            if (state->stateTimer < 0)
            {
                // rayEnemyRocklionPickDirection(ray, enemy);
                // state->vel = fpvMulSc(state->dir, TO_FX_FRAC(1, 10));
                // rayEnemyRocklionAnimateWalking(ray, enemy);     
                
                state->state      = TQ_EN_ROCKLION_ST_ATTACKING;
                state->stateTimer = 1500000 + (esp_random() & 0b11) * 500000;
            }

            // RUN_TIMER_EVERY(state->animTimer, (state->stateTimer > 500000) ? 250000 : 8000, elapsedUs, {
            //     rayEnemyRocklionAnimateWalking(ray, enemy);
            // });

            break;
        }
        case TQ_EN_ROCKLION_ST_ATTACKING:
        {
            state->vel.x            = 0;
            state->vel.y            = 0;
            state->speed            = 0;
            
            state->stateTimer -= elapsedUs;
            if (state->stateTimer < 0)
            {
                state->state      = TQ_EN_ROCKLION_ST_WALKING;
                state->stateTimer = 250000;
                state->stateCounter = 0;
                rayEnemyRocklionPickDirection(ray, enemy);
                state->speed = TO_FX_FRAC(1, 6);
                state->vel = fpvMulSc(state->dir, state->speed);
                rayEnemyRocklionAnimateWalking(ray, enemy);
            }

            RUN_TIMER_EVERY(state->animTimer, 100000, elapsedUs, {
                if(state->state == TQ_EN_ROCKLION_ST_ATTACKING)
                {
                    //Double check state to avoid shooting extra bullet
                    rayEnemyRocklionShoot(ray, enemy);
                }
            });

            break;
        }
        case TQ_EN_ROCKLION_ST_STUNNED:
        {
            state->vel.x            = 0;
            state->vel.y            = 0;
            state->spriteIdx = 3;
            enemy->c.sprite  = state->sprites[state->spriteIdx];
            enemy->c.spriteRotation = 180;

            state->stateTimer -= elapsedUs;
            if (state->stateTimer < 0)
            {
                state->state      = TQ_EN_ROCKLION_ST_WALKING;
                state->stateTimer = 250000;
                state->stateCounter = 9;
                rayEnemyRocklionPickDirection(ray, enemy);
                state->speed = TO_FX_FRAC(1, 6);
                state->vel = fpvMulSc(state->dir, state->speed);
                rayEnemyRocklionAnimateWalking(ray, enemy);
            }
            
            break;
        }
        case TQ_EN_ROCKLION_ST_BUMPED:
        {
            state->stateTimer -= elapsedUs;

            if (state->stateTimer <= 0)
            {
                state->state      = TQ_EN_ROCKLION_ST_WALKING;
                state->stateTimer = 250000;
                state->stateCounter = 9;
                rayEnemyRocklionPickDirection(ray, enemy);
                state->speed = TO_FX_FRAC(1, 6);
                state->vel = fpvMulSc(state->dir, state->speed);
                rayEnemyRocklionAnimateWalking(ray, enemy);
            }
            break;
        }
    }

    // Move half as fast as than the player
    vec_q24_8 delta = {
        .x = (state->vel.x * (int32_t)elapsedUs) / (40000 * 6),
        .y = (state->vel.y * (int32_t)elapsedUs) / (40000 * 6),
    };

    // Get a bounding box for where the enemy is
    rectangle_t bb = rayGetObjBB(&enemy->c);

    // Move the bounding box without moving the enemy yet
    bb.pos.x += delta.x;
    bb.pos.y += delta.y;

    // Update the enemy position if it's in bounds
    if (rayBoundingBoxFitsInMap(ray, bb, NULL))
    {
        enemy->c.posX += delta.x;
        enemy->c.posY += delta.y;
    }
    else
    {
        /*switch(state->state)
        {
            case TQ_EN_ROCKLION_ST_MOVING:
                state->state      = TQ_EN_ROCKLION_ST_IDLE;
                state->stateTimer = 300000;
                break;
            default:*/
                //fpvMulSc(state->dir, TO_FX(-1));
                
                //fpvMulSc(state->vel, TO_FX(-1));
                state->speed = -state->speed;
                state->vel = fpvMulSc(state->dir, state->speed);
                vec_t v      = {.x = state->vel.x, .y = state->vel.y};
                vec_t rv     = rotateVec2d(v, -50 + (esp_random() % 100));
                state->vel.x = rv.x;
                state->vel.y = rv.y;
                //state->vel.x = -state->vel.x;
                //state->vel.y = -state->vel.y;
        /*        break;
        }*/
        
    }

    // Not dead yet!
    return false;
}

/**
 * @brief Function to check if the rocklion collides with the player
 * Touching the rocklion damages and bumps the player
 *
 * @param ray The whole game state
 * @param enemy The rocklion to check for collisions
 * @param player The player to check for collisions
 * @param deltaX The X distance the player is trying to move
 * @param deltaY The Y distance the player is trying to move
 */
void rayEnemyRocklionCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t player, q24_8* deltaX, q24_8* deltaY)
{
    rocklionState_t* state = enemy->state;

   if (state->state != TQ_EN_ROCKLION_ST_STUNNED && enemy->iFrameTimer <= 0)
    {
        checkPlayerEnemyStandardCollision(ray, enemy, player, deltaX, deltaY);
    }
    
}

/**
 * @brief This function is called when the rocklion is hit
 *
 * @param ray The whole game state
 * @param enemy The enemy which was shot
 * @param bullet OBJ_BULLET_ARROW, OBJ_BULLET_BOMB, OBJ_BULLET_BOOMERANG, or OBJ_BULLET_SWORD
 */
void rayEnemyRocklionGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet)
{
    // Convenience pointer
    rocklionState_t* state = enemy->state;

    switch (bullet)
    {
        case OBJ_BULLET_SWORD:
        {
            if (state->state != TQ_EN_ROCKLION_ST_STUNNED)
            {
                // Give the player a bump away from the enemy
                ray->ps.vel.x = ray->p.posX - enemy->c.posX;
                ray->ps.vel.y = ray->p.posY - enemy->c.posY;
                fastNormVec(&ray->ps.vel.x, &ray->ps.vel.y);

                // Bump player for 250ms
                ray->ps.bumpTimer = 250000;
            }
            else if (enemy->iFrameTimer <= 0)
            {
                enemy->health--;
                enemy->iFrameTimer = ENEMY_DEFAULT_IFRAMES_US;

                // Give the rocklion a bump away from the player
                state->vel.x = enemy->c.posX - ray->p.posX;
                state->vel.y = enemy->c.posY - ray->p.posY;
                fastNormVec(&state->vel.x, &state->vel.y);

                state->state      = TQ_EN_ROCKLION_ST_BUMPED;
                state->stateTimer = 250000;
            }
            break;
        }
        case OBJ_BULLET_ARROW:
        case OBJ_BULLET_BOMB:
        {
            enemy->health = -1;
            break;
        }
        case OBJ_BULLET_BOOMERANG:
        {
            if(state->state != TQ_EN_ROCKLION_ST_CHARGING && state->state != TQ_EN_ROCKLION_ST_ATTACKING)
            {
                // Give the rocklion a bump away from the player
                // state->vel.x = enemy->c.posX - ray->p.posX;
                // state->vel.y = enemy->c.posY - ray->p.posY;
                // fastNormVec(&state->vel.x, &state->vel.y);

                if(state->state != TQ_EN_ROCKLION_ST_STUNNED)
                {
                    state->state      = TQ_EN_ROCKLION_ST_STUNNED;
                    state->stateTimer = 5000000;
                }
                else
                {
                    state->stateTimer += 50000;
                }
            }
            
            break;
        }
        case OBJ_BULLET_SHIELD_0:
        case OBJ_BULLET_SHIELD_1:
        case OBJ_BULLET_SHIELD_2:
        case OBJ_BULLET_SHIELD_3:
        {
            enemy->health--;
            enemy->iFrameTimer = ENEMY_DEFAULT_IFRAMES_US;

            state->state      = TQ_EN_ROCKLION_ST_BUMPED;
            state->stateTimer = 250000;
            break;
        }
        default:
        {
            return;
        }
    }
}
