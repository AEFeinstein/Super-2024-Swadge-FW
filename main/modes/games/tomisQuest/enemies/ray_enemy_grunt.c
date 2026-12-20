//==============================================================================
// Includes
//==============================================================================

#include "ray_enemy.h"
#include "ray_enemy_grunt.h"

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    vec_q24_8 dir;     ///< The direction the grunt is facing
    int32_t dirTimer;  ///< A timer to randomly pick new directions to face
    vec_q24_8 bumpVel; ///< The direction the grunt got bumped
    int32_t bumpTimer; ///< A timer to use bumpVel instead of dir for movement
    wsg_t* sprites[4][3];
    int32_t animTimer;
    int8_t spriteDirIdx;
    int8_t spriteCycleIdx;
} gruntState_t;

//==============================================================================
// Const data
//==============================================================================

static const int walkCycle[] = {0, 1, 2, 1};

//==============================================================================
// Function Declarations
//==============================================================================

static bool rayEnemyGruntMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs);
static void rayEnemyGruntCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial,
                                              rectangle_t player, q24_8* deltaX, q24_8* deltaY);
static bool rayEnemyGruntGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData);
static void rayEnemyGruntPickDirection(rayEnemy_t* enemy);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Initialize a grunt
 *
 * @param ray The whole game state
 * @param e The grunt to initialize
 */
void rayInitEnemyGrunt(ray_t* ray, rayEnemy_t* e)
{
    // Grunt has 3hp to not die
    e->health = 3;

    // Allocate state for this enemy
    e->state = heap_caps_calloc(1, sizeof(gruntState_t), MALLOC_CAP_8BIT);

    gruntState_t* gs = e->state;

    // Load sprites
    gs->sprites[0][0] = loadTexture(ray, OBJ_ENEMY_ELEPHANT_WSG, OBJ_ENEMY_ELEPHANT);
    gs->sprites[0][1] = loadTexture(ray, OBJ_ENEMY_ELEPHANT_D2_WSG, EMPTY);
    gs->sprites[0][2] = loadTexture(ray, OBJ_ENEMY_ELEPHANT_D3_WSG, EMPTY);

    gs->sprites[1][0] = loadTexture(ray, OBJ_ENEMY_ELEPHANT_L1_WSG, EMPTY);
    gs->sprites[1][1] = loadTexture(ray, OBJ_ENEMY_ELEPHANT_L2_WSG, EMPTY);
    gs->sprites[1][2] = loadTexture(ray, OBJ_ENEMY_ELEPHANT_L3_WSG, EMPTY);

    gs->sprites[2][0] = loadTexture(ray, OBJ_ENEMY_ELEPHANT_U1_WSG, EMPTY);
    gs->sprites[2][1] = loadTexture(ray, OBJ_ENEMY_ELEPHANT_U2_WSG, EMPTY);
    gs->sprites[2][2] = loadTexture(ray, OBJ_ENEMY_ELEPHANT_U3_WSG, EMPTY);

    gs->sprites[3][0] = loadTexture(ray, OBJ_ENEMY_ELEPHANT_R1_WSG, EMPTY);
    gs->sprites[3][1] = loadTexture(ray, OBJ_ENEMY_ELEPHANT_R2_WSG, EMPTY);
    gs->sprites[3][2] = loadTexture(ray, OBJ_ENEMY_ELEPHANT_R3_WSG, EMPTY);

    gs->spriteDirIdx   = 0;
    gs->spriteCycleIdx = 0;
    e->c.sprite        = gs->sprites[gs->spriteDirIdx][walkCycle[gs->spriteCycleIdx]];
    e->portrait        = e->c.sprite;

    // Set function pointers
    e->mainFn           = rayEnemyGruntMain;
    e->collisionFn      = rayEnemyGruntCheckPlayerCollision;
    e->getShotFn        = rayEnemyGruntGetShot;
    e->dropAfterDeathFn = rayEnemyStandardItemDrop;

    // Pick a random direction to start traveling
    rayEnemyGruntPickDirection(e);
}

/**
 * @brief Pick a new direction for the grunt to travel, adjusting direction and sprite mirroring
 *
 * @param enemy The grunt which is picking a new direction to travel
 */
static void rayEnemyGruntPickDirection(rayEnemy_t* enemy)
{
    gruntState_t* state = enemy->state;

    // Pick a random cardinal direction
    state->dir.x = 0;
    state->dir.y = 0;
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
 * @brief Main loop for the Grunt enemy. Handles movement logic.
 *
 * @param ray The whole game state
 * @param enemy The Grunt enemy
 * @param elapsedUs The time since this function was last called
 * @return true if this enemy is dead (after any death animations), false if it is alive
 */
bool rayEnemyGruntMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs)
{
    // Return if dead for cleanup
    if (enemy->health <= 0)
    {
        return true;
    }

    // Casted pointer for convenience
    gruntState_t* state = enemy->state;

    // Change direction every second
    RUN_TIMER_EVERY(state->dirTimer, 1000000, elapsedUs, { rayEnemyGruntPickDirection(enemy); });

    // Quarter second animation timer
    RUN_TIMER_EVERY(state->animTimer, 250000, elapsedUs, {
        state->spriteCycleIdx++;
        if (state->spriteCycleIdx == ARRAY_SIZE(walkCycle))
        {
            state->spriteCycleIdx = 0;
        }
        enemy->c.sprite = state->sprites[state->spriteDirIdx][walkCycle[state->spriteCycleIdx]];
    });

    // Pick the velocity to use based on bumpTimer
    vec_q24_8 dir;
    if (state->bumpTimer > 0)
    {
        state->bumpTimer -= elapsedUs;
        dir = state->bumpVel;
    }
    else
    {
        dir = state->dir;
    }

    // Move half as fast as than the player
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
        // Can't move this way, pick a new direction
        rayEnemyGruntPickDirection(enemy);
        state->dirTimer = 0;
    }

    // Not dead yet!
    return false;
}

/**
 * @brief Function to check if the grunt collides with the player
 * Touching the grunt damages and bumps the player
 *
 * @param ray The whole game state
 * @param enemy The grunt to check for collisions
 * @param playerInitial The initial position of the player to check
 * @param player The player position after moving to check for collisions
 * @param deltaX The X distance the player is trying to move
 * @param deltaY The Y distance the player is trying to move
 */
void rayEnemyGruntCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial, rectangle_t player,
                                       q24_8* deltaX, q24_8* deltaY)
{
    checkPlayerEnemyStandardCollision(ray, enemy, playerInitial, player, deltaX, deltaY);
}

/**
 * @brief This function is called when the grunt is hit
 *
 * @param ray The whole game state
 * @param enemy The enemy which was shot
 * @param bullet OBJ_BULLET_ARROW, OBJ_BULLET_BOMB, OBJ_BULLET_BOOMERANG, or OBJ_BULLET_SWORD
 * @return true if the enemy was damaged, false otherwise
 */
bool rayEnemyGruntGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData)
{
    // Convenience pointer
    gruntState_t* state = enemy->state;

    switch (bullet)
    {
        case OBJ_BULLET_SWORD:
        {
            // Give the player a bump away from the grunt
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
