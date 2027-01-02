//==============================================================================
// Includes
//==============================================================================

#include "ray_enemy.h"
#include "ray_enemy_caromedary.h"

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    vec_q24_8 dir;        ///< The direction the caromedary is facing
    vec_q24_8 bumpVel;    ///< The direction the caromedary got bumped
    int32_t bumpTimer;    ///< A timer to use bumpVel instead of dir for movement
    wsg_t* sprites[4][4]; ///< All possible Caromedary sprites
    int32_t spriteDirIdx; ///< Index for the walk cycle
    int32_t walkIdx;      ///< Index within the walk cycle
    int32_t animTimer;    /// Timer for iterating the walk cycle
} caromedaryState_t;

//==============================================================================
// Function Declarations
//==============================================================================

static bool rayEnemyCaromedaryMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs);
static void rayEnemyCaromedaryCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial,
                                                   rectangle_t player, q24_8* deltaX, q24_8* deltaY);
static bool rayEnemyCaromedaryGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData);
static void rayEnemyCaromedaryPickDirection(rayEnemy_t* enemy);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Initialize a caromedary
 *
 * @param ray The whole game state
 * @param e The caromedary to initialize
 */
void rayInitEnemyCaromedary(ray_t* ray, rayEnemy_t* e)
{
    // Caromedary has 3hp to not die
    e->health = 3;

    // Allocate state for this enemy
    e->state              = heap_caps_calloc(1, sizeof(caromedaryState_t), MALLOC_CAP_8BIT);
    caromedaryState_t* cs = e->state;

    // Allocate all sprites
    cs->sprites[0][0] = loadTexture(ray, OBJ_ENEMY_CAMEL_WSG, OBJ_ENEMY_CAMEL);
    cs->sprites[0][1] = loadTexture(ray, OBJ_ENEMY_CAMEL_DL2_WSG, EMPTY);
    cs->sprites[0][2] = loadTexture(ray, OBJ_ENEMY_CAMEL_DL3_WSG, EMPTY);
    cs->sprites[0][3] = loadTexture(ray, OBJ_ENEMY_CAMEL_DL4_WSG, EMPTY);
    cs->sprites[1][0] = loadTexture(ray, OBJ_ENEMY_CAMEL_UL1_WSG, EMPTY);
    cs->sprites[1][1] = loadTexture(ray, OBJ_ENEMY_CAMEL_UL2_WSG, EMPTY);
    cs->sprites[1][2] = loadTexture(ray, OBJ_ENEMY_CAMEL_UL3_WSG, EMPTY);
    cs->sprites[1][3] = loadTexture(ray, OBJ_ENEMY_CAMEL_UL4_WSG, EMPTY);
    cs->sprites[2][0] = loadTexture(ray, OBJ_ENEMY_CAMEL_UR1_WSG, EMPTY);
    cs->sprites[2][1] = loadTexture(ray, OBJ_ENEMY_CAMEL_UR2_WSG, EMPTY);
    cs->sprites[2][2] = loadTexture(ray, OBJ_ENEMY_CAMEL_UR3_WSG, EMPTY);
    cs->sprites[2][3] = loadTexture(ray, OBJ_ENEMY_CAMEL_UR4_WSG, EMPTY);
    cs->sprites[3][0] = loadTexture(ray, OBJ_ENEMY_CAMEL_DR1_WSG, EMPTY);
    cs->sprites[3][1] = loadTexture(ray, OBJ_ENEMY_CAMEL_DR2_WSG, EMPTY);
    cs->sprites[3][2] = loadTexture(ray, OBJ_ENEMY_CAMEL_DR3_WSG, EMPTY);
    cs->sprites[3][3] = loadTexture(ray, OBJ_ENEMY_CAMEL_DR4_WSG, EMPTY);

    // Just in case
    e->portrait = cs->sprites[0][0];

    // Set function pointers
    e->mainFn           = rayEnemyCaromedaryMain;
    e->collisionFn      = rayEnemyCaromedaryCheckPlayerCollision;
    e->getShotFn        = rayEnemyCaromedaryGetShot;
    e->dropAfterDeathFn = rayEnemyStandardItemDrop;

    // Pick a random direction to start traveling.
    // This also selects the sprite
    rayEnemyCaromedaryPickDirection(e);
}

/**
 * @brief Pick the caromedary's sprite based on the current direction
 *
 * @param cs The caromedary state
 * @return wsg_t* The selected sprite
 */
static wsg_t* setSpriteFromDir(caromedaryState_t* cs)
{
    if (cs->dir.x > 0)
    {
        if (cs->dir.y > 0)
        {
            cs->spriteDirIdx = 3;
        }
        else
        {
            cs->spriteDirIdx = 2;
        }
    }
    else
    {
        if (cs->dir.y > 0)
        {
            cs->spriteDirIdx = 0;
        }
        else
        {
            cs->spriteDirIdx = 1;
        }
    }

    return cs->sprites[cs->spriteDirIdx][cs->walkIdx];
}

/**
 * @brief Pick a new direction for the caromedary to travel, adjusting direction and sprite rotation
 *
 * @param enemy The caromedary which is picking a new direction to travel
 */
static void rayEnemyCaromedaryPickDirection(rayEnemy_t* enemy)
{
    caromedaryState_t* cs = enemy->state;

    // Pick a random diagonal direction

    // 0.70710678118 in q24_8, to get a diagonal unit vector
    q24_8 rootOneHalf = 181;
    int32_t rand      = esp_random();
    cs->dir.x         = (rand & 0x01) ? rootOneHalf : -rootOneHalf;
    cs->dir.y         = (rand & 0x02) ? rootOneHalf : -rootOneHalf;
    enemy->c.sprite   = setSpriteFromDir(cs);
}

/**
 * @brief Main loop for the Caromedary enemy. Handles movement logic.
 *
 * @param ray The whole game state
 * @param enemy The Caromedary enemy
 * @param elapsedUs The time since this function was last called
 * @return true if this enemy is dead (after any death animations), false if it is alive
 */
bool rayEnemyCaromedaryMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs)
{
    // Return if dead for cleanup
    if (enemy->health <= 0)
    {
        return true;
    }

    // Casted pointer for convenience
    caromedaryState_t* cs = enemy->state;

    // Animate running
    RUN_TIMER_EVERY(cs->animTimer, 250000, elapsedUs, {
        cs->walkIdx++;
        if (4 == cs->walkIdx)
        {
            cs->walkIdx = 0;
        }
        enemy->c.sprite = cs->sprites[cs->spriteDirIdx][cs->walkIdx];
    });

    // Pick the velocity to use based on bumpTimer
    vec_q24_8 dir;
    if (cs->bumpTimer > 0)
    {
        cs->bumpTimer -= elapsedUs;
        dir = cs->bumpVel;
    }
    else
    {
        dir = cs->dir;
    }

    // Move as fast as the player
    vec_q24_8 delta = {
        .x = (dir.x * (int32_t)elapsedUs) / (44000 * 5),
        .y = (dir.y * (int32_t)elapsedUs) / (44000 * 5),
    };

    // Get a bounding box for where the enemy is
    rectangle_t bb = rayGetObjBB(&enemy->c);

    // Move the bounding box without moving the enemy yet
    bb.pos.x += delta.x;
    bb.pos.y += delta.y;

    // Update the enemy position if it's in bounds
    vec_t collision;
    if (rayBoundingBoxFitsInMap(ray, bb, true, &collision))
    {
        enemy->c.posX += delta.x;
        enemy->c.posY += delta.y;
    }
    else
    {
        // Can't move this way, bounce off the wall
        if (collision.x)
        {
            cs->dir.x *= -1;
        }
        if (collision.y)
        {
            cs->dir.y *= -1;
        }
        enemy->c.sprite = setSpriteFromDir(cs);
    }

    // Not dead yet!
    return false;
}

/**
 * @brief Function to check if the caromedary collides with the player
 * Touching the caromedary damages and bumps the player
 *
 * @param ray The whole game state
 * @param enemy The caromedary to check for collisions
 * @param playerInitial The initial position of the player to check
 * @param player The player position after moving to check for collisions
 * @param deltaX The X distance the player is trying to move
 * @param deltaY The Y distance the player is trying to move
 */
void rayEnemyCaromedaryCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial,
                                            rectangle_t player, q24_8* deltaX, q24_8* deltaY)
{
    checkPlayerEnemyStandardCollision(ray, enemy, playerInitial, player, deltaX, deltaY);
}

/**
 * @brief This function is called when the caromedary is hit
 *
 * @param ray The whole game state
 * @param enemy The enemy which was shot
 * @param bullet OBJ_BULLET_ARROW, OBJ_BULLET_BOMB, OBJ_BULLET_BOOMERANG, or OBJ_BULLET_SWORD
 * @return true if the enemy was damaged, false otherwise
 */
bool rayEnemyCaromedaryGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData)
{
    // Convenience pointer
    caromedaryState_t* state = enemy->state;

    switch (bullet)
    {
        case OBJ_BULLET_SWORD:
        {
            // Give the player a bump away from the caromedary
            state->bumpVel.x = enemy->c.posX - ray->p.posX;
            state->bumpVel.y = enemy->c.posY - ray->p.posY;
            fastNormVec(&state->bumpVel.x, &state->bumpVel.y);

            // Bump for 250ms
            state->bumpTimer = 250000;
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
