//==============================================================================
// Includes
//==============================================================================

#include "ray_enemy.h"
#include "ray_enemy_guard.h"
#include "2d_renderer.h"

//==============================================================================
// Enums
//==============================================================================

typedef enum
{
    TQ_EN_GUARD_ST_WATCHING,
    TQ_EN_GUARD_ST_CHASING,
    TQ_EN_GUARD_ST_BUMPED
} guardStateIndex_t;

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    guardStateIndex_t state;
    int32_t stateTimer;
    vec_q24_8 dir; ///< The direction the guard is facing
    vec_q24_8 vel; ///< The direction the guard got bumped
    wsg_t* sprites[4][3];
    int32_t animTimer;
    int8_t spriteDirIdx;
    int8_t spriteCycleIdx;
} guardState_t;

//==============================================================================
// Const data
//==============================================================================

static const int walkCycle[] = {0, 1, 2, 1};

//==============================================================================
// Function Declarations
//==============================================================================

static bool rayEnemyGuardMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs);
static void rayEnemyGuardCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial,
                                              rectangle_t player, q24_8* deltaX, q24_8* deltaY);
static bool rayEnemyGuardGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData);
static void rayEnemyGuardPickDirection(rayEnemy_t* enemy);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Initialize a guard
 *
 * @param ray The whole game state
 * @param e The guard to initialize
 */
void rayInitEnemyGuard(ray_t* ray, rayEnemy_t* e)
{
    // Guard has 3hp to not die
    e->health = 3;

    // Allocate state for this enemy
    e->state = heap_caps_calloc(1, sizeof(guardState_t), MALLOC_CAP_8BIT);

    guardState_t* gs = e->state;

    // Load sprites
    gs->sprites[0][0] = loadTexture(ray, OBJ_ENEMY_GOOSE_WSG, OBJ_ENEMY_GOOSE);
    gs->sprites[0][1] = loadTexture(ray, OBJ_ENEMY_GOOSE_WD2_WSG, EMPTY);
    gs->sprites[0][2] = loadTexture(ray, OBJ_ENEMY_GOOSE_WD3_WSG, EMPTY);

    gs->sprites[1][0] = loadTexture(ray, OBJ_ENEMY_GOOSE_WL1_WSG, EMPTY);
    gs->sprites[1][1] = loadTexture(ray, OBJ_ENEMY_GOOSE_WL2_WSG, EMPTY);
    gs->sprites[1][2] = loadTexture(ray, OBJ_ENEMY_GOOSE_WL3_WSG, EMPTY);

    gs->sprites[2][0] = loadTexture(ray, OBJ_ENEMY_GOOSE_WU1_WSG, EMPTY);
    gs->sprites[2][1] = loadTexture(ray, OBJ_ENEMY_GOOSE_WU2_WSG, EMPTY);
    gs->sprites[2][2] = loadTexture(ray, OBJ_ENEMY_GOOSE_WU3_WSG, EMPTY);

    gs->sprites[3][0] = loadTexture(ray, OBJ_ENEMY_GOOSE_WR1_WSG, EMPTY);
    gs->sprites[3][1] = loadTexture(ray, OBJ_ENEMY_GOOSE_WR2_WSG, EMPTY);
    gs->sprites[3][2] = loadTexture(ray, OBJ_ENEMY_GOOSE_WR3_WSG, EMPTY);

    gs->spriteDirIdx   = 0;
    gs->spriteCycleIdx = 1;
    e->c.sprite        = gs->sprites[gs->spriteDirIdx][walkCycle[gs->spriteCycleIdx]];
    e->portrait        = e->c.sprite;

    ((guardState_t*)e->state)->state      = TQ_EN_GUARD_ST_WATCHING;
    ((guardState_t*)e->state)->stateTimer = -1;

    // Set function pointers
    e->mainFn           = rayEnemyGuardMain;
    e->collisionFn      = rayEnemyGuardCheckPlayerCollision;
    e->getShotFn        = rayEnemyGuardGetShot;
    e->dropAfterDeathFn = rayEnemyStandardItemDrop;

    // Pick a random direction to start watching
    rayEnemyGuardPickDirection(e);
}

/**
 * @brief Pick a new direction for the guard to travel, adjusting direction and sprite rotation
 *
 * @param enemy The guard which is picking a new direction to travel
 */
static void rayEnemyGuardPickDirection(rayEnemy_t* enemy)
{
    guardState_t* state = enemy->state;

    // Pick a random cardinal direction
    state->dir.x            = 0;
    state->dir.y            = 0;
    enemy->c.spriteRotation = 0;
    switch (esp_random() & 0x03)
    {
        case 0x00:
        {
            state->dir.x        = TO_FX_FRAC(1, 2);
            state->spriteDirIdx = 3;
            break;
        }
        case 0x01:
        {
            state->dir.x        = -TO_FX_FRAC(1, 2);
            state->spriteDirIdx = 1;
            break;
        }
        case 0x02:
        {
            state->dir.y        = TO_FX_FRAC(1, 2);
            state->spriteDirIdx = 0;
            break;
        }
        case 0x03:
        {
            state->dir.y        = -TO_FX_FRAC(1, 2);
            state->spriteDirIdx = 2;
            break;
        }
    }

    enemy->c.sprite = state->sprites[state->spriteDirIdx][walkCycle[state->spriteCycleIdx]];
}

/**
 * @brief Main loop for the Guard enemy. Handles movement logic.
 *
 * @param ray The whole game state
 * @param enemy The Guard enemy
 * @param elapsedUs The time since this function was last called
 * @return true if this enemy is dead (after any death animations), false if it is alive
 */
bool rayEnemyGuardMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs)
{
    // Return if dead for cleanup
    if (enemy->health <= 0)
    {
        return true;
    }

    // Casted pointer for convenience
    guardState_t* state = enemy->state;

    // Quarter second animation timer when not in the watching state
    if (TQ_EN_GUARD_ST_WATCHING != state->state)
    {
        // Quarter second animation timer
        RUN_TIMER_EVERY(state->animTimer, 250000, elapsedUs, {
            state->spriteCycleIdx++;
            if (state->spriteCycleIdx == ARRAY_SIZE(walkCycle))
            {
                state->spriteCycleIdx = 0;
            }
            enemy->c.sprite = state->sprites[state->spriteDirIdx][walkCycle[state->spriteCycleIdx]];
        });
    }

    switch (state->state)
    {
        case TQ_EN_GUARD_ST_WATCHING:
        default:
        {
            // Change direction every second
            RUN_TIMER_EVERY(state->stateTimer, 1000000, elapsedUs, { rayEnemyGuardPickDirection(enemy); });

            state->vel.x = 0;
            state->vel.y = 0;

            rectangle_t sightRect;
            q24_8 sightDist  = TO_FX(8);
            q24_8 sightWidth = TO_FX(2);
            if (state->dir.x)
            {
                if (state->dir.x < 0)
                {
                    // box to the left
                    sightRect.pos.x  = enemy->c.posX - sightDist;
                    sightRect.pos.y  = enemy->c.posY - sightWidth / 2;
                    sightRect.height = sightWidth;
                    sightRect.width  = sightDist;
                }
                else
                {
                    // box to the right
                    sightRect.pos.x  = enemy->c.posX;
                    sightRect.pos.y  = enemy->c.posY - sightWidth / 2;
                    sightRect.height = sightWidth;
                    sightRect.width  = sightDist;
                }
            }
            else
            {
                if (state->dir.y < 0)
                {
                    // box up
                    sightRect.pos.x  = enemy->c.posX - sightWidth / 2;
                    sightRect.pos.y  = enemy->c.posY - sightDist;
                    sightRect.height = sightDist;
                    sightRect.width  = sightWidth;
                }
                else
                {
                    // box down
                    sightRect.pos.x  = enemy->c.posX - sightWidth / 2;
                    sightRect.pos.y  = enemy->c.posY;
                    sightRect.height = sightDist;
                    sightRect.width  = sightWidth;
                }
            }

            // Uncomment to see where the guard is looking
            // drawRect(TO_PX(sightRect.pos.x) - ray->camera.x,                    //
            //          TO_PX(sightRect.pos.y) - ray->camera.y,                    //
            //          TO_PX(sightRect.pos.x + sightRect.width) - ray->camera.x,  //
            //          TO_PX(sightRect.pos.y + sightRect.height) - ray->camera.y, //
            //          c000);

            if (rectRectIntersection(rayGetPlayerBB(ray), sightRect, NULL))
            {
                state->state      = TQ_EN_GUARD_ST_CHASING;
                state->stateTimer = 5000000; // 5 seconds
            }

            break;
        }
        case TQ_EN_GUARD_ST_CHASING:
        {
            state->vel.x = (ray->p.posX - enemy->c.posX);
            state->vel.y = (ray->p.posY - enemy->c.posY);
            fastNormVec(&state->vel.x, &state->vel.y);

            if (ABS(state->vel.x) > ABS(state->vel.y))
            {
                if (state->vel.x > 0)
                {
                    // Going right
                    state->spriteDirIdx = 3;
                }
                else
                {
                    // going left
                    state->spriteDirIdx = 1;
                }
            }
            else
            {
                if (state->vel.y > 0)
                {
                    // going up
                    state->spriteDirIdx = 0;
                }
                else
                {
                    // going down
                    state->spriteDirIdx = 2;
                }
            }
            enemy->c.sprite = state->sprites[state->spriteDirIdx][walkCycle[state->spriteCycleIdx]];

            state->vel = fpvMulSc(state->vel, TO_FX_FRAC(3, 5));

            state->stateTimer -= elapsedUs;
            if (state->stateTimer < 0)
            {
                state->state          = TQ_EN_GUARD_ST_WATCHING;
                state->spriteCycleIdx = 1;
            }

            break;
        }
        case TQ_EN_GUARD_ST_BUMPED:
        {
            state->stateTimer -= elapsedUs;

            if (state->stateTimer <= 0)
            {
                state->state      = TQ_EN_GUARD_ST_CHASING;
                state->stateTimer = 5000000;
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
    if (rayBoundingBoxFitsInMap(ray, bb, true, NULL))
    {
        enemy->c.posX += delta.x;
        enemy->c.posY += delta.y;
    }
    else
    {
        // Guards aren't smart enough to move around obstacles, so they just get stuck a little
    }

    // Not dead yet!
    return false;
}

/**
 * @brief Function to check if the guard collides with the player
 * Touching the guard damages and bumps the player
 *
 * @param ray The whole game state
 * @param enemy The guard to check for collisions
 * @param playerInitial The initial position of the player to check
 * @param player The player position after moving to check for collisions
 * @param deltaX The X distance the player is trying to move
 * @param deltaY The Y distance the player is trying to move
 */
void rayEnemyGuardCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial, rectangle_t player,
                                       q24_8* deltaX, q24_8* deltaY)
{
    checkPlayerEnemyStandardCollision(ray, enemy, playerInitial, player, deltaX, deltaY);
}

/**
 * @brief This function is called when the guard is hit
 *
 * @param ray The whole game state
 * @param enemy The enemy which was shot
 * @param bullet OBJ_BULLET_ARROW, OBJ_BULLET_BOMB, OBJ_BULLET_BOOMERANG, or OBJ_BULLET_SWORD
 * @return true if the enemy was damaged, false otherwise
 */
bool rayEnemyGuardGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData)
{
    // Convenience pointer
    guardState_t* state = enemy->state;

    switch (bullet)
    {
        case OBJ_BULLET_SWORD:
        {
            // Give the player a bump away from the guard
            state->vel.x = enemy->c.posX - ray->p.posX;
            state->vel.y = enemy->c.posY - ray->p.posY;
            fastNormVec(&state->vel.x, &state->vel.y);

            // Bump for 250ms
            state->state      = TQ_EN_GUARD_ST_BUMPED;
            state->stateTimer = 250000;
        }
        // fall through
        case OBJ_BULLET_ARROW:
        case OBJ_BULLET_BOMB:
        case OBJ_BULLET_BOOMERANG:
        case OBJ_BULLET_SHIELD_0:
        case OBJ_BULLET_SHIELD_1:
        case OBJ_BULLET_SHIELD_2:
        case OBJ_BULLET_SHIELD_3:
        {
            enemy->health--;
            enemy->iFrameTimer = ENEMY_DEFAULT_IFRAMES_US;
            return true;
        }
        default:
        {
            return false;
        }
    }
}
