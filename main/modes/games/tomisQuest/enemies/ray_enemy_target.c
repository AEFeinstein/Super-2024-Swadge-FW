//==============================================================================
// Includes
//==============================================================================

#include "ray_enemy.h"
#include "ray_enemy_target.h"

//==============================================================================
// Defines
//==============================================================================

#define TARGET_SPEED TO_FX_FRAC(3, 4)

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    vec_q24_8 dir;     ///< The direction the target is facing
    vec_q24_8 bumpVel; ///< The direction the target got bumped
    int32_t bumpTimer; ///< A timer to use bumpVel instead of dir for movement
    wsg_t* sprites[2];
    int32_t animTimer;
    int32_t spriteIdx;
} targetState_t;

//==============================================================================
// Function Declarations
//==============================================================================

static bool rayEnemyTargetMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs);
static void rayEnemyTargetCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial,
                                               rectangle_t player, q24_8* deltaX, q24_8* deltaY);
static bool rayEnemyTargetGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData);
static void rayEnemyTargetPickDirection(rayEnemy_t* enemy, rayPlayer_t* player);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Initialize a target
 *
 * @param ray The whole game state
 * @param e The target to initialize
 */
void rayInitEnemyTarget(ray_t* ray, rayEnemy_t* e)
{
    // Target has 3hp to not die
    e->health = 3;

    // Allocate state for this enemy
    e->state = heap_caps_calloc(1, sizeof(targetState_t), MALLOC_CAP_8BIT);

    // Set function pointers
    e->mainFn           = rayEnemyTargetMain;
    e->collisionFn      = rayEnemyTargetCheckPlayerCollision;
    e->getShotFn        = rayEnemyTargetGetShot;
    e->dropAfterDeathFn = rayEnemyStandardItemDrop;

    // Start walking orthogonal to the player
    targetState_t* ts = e->state;
    ts->dir.x         = 0;
    ts->dir.y         = TARGET_SPEED;
    rayEnemyTargetPickDirection(e, &ray->p);

    // Set up sprites
    ts->sprites[0] = loadTexture(ray, OBJ_ENEMY_TARGET_WSG, OBJ_ENEMY_TARGET);
    ts->sprites[1] = loadTexture(ray, OBJ_ENEMY_TARGET_1_WSG, OBJ_ENEMY_TARGET);
    ts->spriteIdx  = 0;
    e->c.sprite    = ts->sprites[ts->spriteIdx];
    e->portrait    = ts->sprites[0];
}

/**
 * @brief Pick a new direction for the target to travel, orthogonal to the player
 *
 * @param enemy The target which is picking a new direction to travel
 */
static void rayEnemyTargetPickDirection(rayEnemy_t* enemy, rayPlayer_t* player)
{
    targetState_t* ts = enemy->state;

    int32_t xDiff = ABS(enemy->c.posX - player->posX);
    int32_t yDiff = ABS(enemy->c.posY - player->posY);

    // Move orthogonally
    if (xDiff > yDiff)
    {
        // Only change if not moving on this axis already
        if (0 != ts->dir.x)
        {
            // Move vertically
            ts->dir.x = 0;
            ts->dir.y = TARGET_SPEED;
        }
    }
    else
    {
        // Only change if not moving on this axis already
        if (0 != ts->dir.y)
        {
            // Move horizontally
            ts->dir.x = TARGET_SPEED;
            ts->dir.y = 0;
        }
    }
}

/**
 * @brief Main loop for the Target enemy. Handles movement logic.
 *
 * @param ray The whole game state
 * @param enemy The Target enemy
 * @param elapsedUs The time since this function was last called
 * @return true if this enemy is dead (after any death animations), false if it is alive
 */
bool rayEnemyTargetMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs)
{
    // Return if dead for cleanup
    if (enemy->health <= 0)
    {
        return true;
    }

    // Casted pointer for convenience
    targetState_t* ts = enemy->state;

    // Animation timer
    RUN_TIMER_EVERY(ts->animTimer, 250000, elapsedUs, {
        ts->spriteIdx++;
        if (ts->spriteIdx >= ARRAY_SIZE(ts->sprites))
        {
            ts->spriteIdx = 0;
        }
        enemy->c.sprite = ts->sprites[ts->spriteIdx];
    });

    // Check if direction should be changed
    rayEnemyTargetPickDirection(enemy, &ray->p);

    // Pick the velocity to use based on bumpTimer
    vec_q24_8 dir;
    if (ts->bumpTimer > 0)
    {
        ts->bumpTimer -= elapsedUs;
        dir = ts->bumpVel;
    }
    else
    {
        dir = ts->dir;
    }

    // Velocity * time == position
    vec_q24_8 delta = {
        .x = (dir.x * (int32_t)elapsedUs) / (40000 * 6),
        .y = (dir.y * (int32_t)elapsedUs) / (40000 * 6),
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
        // Can't move this way, reverse direction (this reverses both axes, but one is always 0)
        ts->dir.x *= -1;
        ts->dir.y *= -1;
    }

    // Not dead yet!
    return false;
}

/**
 * @brief Function to check if the target collides with the player
 * Touching the target damages and bumps the player
 *
 * @param ray The whole game state
 * @param enemy The target to check for collisions
 * @param playerInitial The initial position of the player to check
 * @param player The player position after moving to check for collisions
 * @param deltaX The X distance the player is trying to move
 * @param deltaY The Y distance the player is trying to move
 */
void rayEnemyTargetCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial, rectangle_t player,
                                        q24_8* deltaX, q24_8* deltaY)
{
    checkPlayerEnemyStandardCollision(ray, enemy, playerInitial, player, deltaX, deltaY);
}

/**
 * @brief This function is called when the target is hit
 *
 * @param ray The whole game state
 * @param enemy The enemy which was shot
 * @param bullet OBJ_BULLET_ARROW, OBJ_BULLET_BOMB, OBJ_BULLET_BOOMERANG, or OBJ_BULLET_SWORD
 * @return true if the enemy was damaged, false otherwise
 */
bool rayEnemyTargetGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData)
{
    // Convenience pointer
    targetState_t* ts = enemy->state;

    switch (bullet)
    {
        case OBJ_BULLET_ARROW:
        {
            // Decrement health
            enemy->health--;

            // Bump the target away from the arrow
            int32_t xDiff = ABS(enemy->c.posX - bData->c.posX);
            int32_t yDiff = ABS(enemy->c.posY - bData->c.posY);
            if (xDiff > yDiff)
            {
                ts->bumpVel.x = enemy->c.posX - bData->c.posX > 0 ? TO_FX(1) : TO_FX(-1);
                ts->bumpVel.y = 0;
            }
            else
            {
                ts->bumpVel.x = 0;
                ts->bumpVel.y = enemy->c.posY - bData->c.posY > 0 ? TO_FX(1) : TO_FX(-1);
            }

            // Bump for 250ms
            ts->bumpTimer = 250000;

            // Run iframes
            enemy->iFrameTimer = ENEMY_DEFAULT_IFRAMES_US;
            return true;
        }
        default:
        case OBJ_BULLET_SWORD:
        case OBJ_BULLET_BOMB:
        case OBJ_BULLET_BOOMERANG:
        case OBJ_BULLET_SHIELD_0:
        case OBJ_BULLET_SHIELD_1:
        case OBJ_BULLET_SHIELD_2:
        case OBJ_BULLET_SHIELD_3:
        {
            // Can only be hurt by arrows
            return false;
        }
    }
}
