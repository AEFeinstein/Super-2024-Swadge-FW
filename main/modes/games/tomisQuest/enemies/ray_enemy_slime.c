//==============================================================================
// Includes
//==============================================================================

#include "ray_enemy.h"
#include "ray_enemy_slime.h"

//==============================================================================
// Enums
//==============================================================================

typedef enum
{
    TQ_EN_SLIME_ST_IDLE,
    TQ_EN_SLIME_ST_MOVING,
    TQ_EN_SLIME_ST_STUNNED,
    TQ_EN_SLIME_ST_BUMPED
} slimeStateIndex_t;

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    slimeStateIndex_t state;
    int32_t stateTimer;
    vec_q24_8 dir; ///< The direction the slime is facing
    vec_q24_8 vel; ///< The direction the slime got bumped
    wsg_t* sprites[3];
    int32_t animTimer;
    int8_t spriteIdx;
} slimeState_t;

//==============================================================================
// Function Declarations
//==============================================================================

static bool rayEnemySlimeMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs);
static void rayEnemySlimeCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t player, q24_8* deltaX,
                                              q24_8* deltaY);
static void rayEnemySlimeGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet);
static void rayEnemySlimePickDirection(rayEnemy_t* enemy);
static void rayEnemySlimeShoot(ray_t* ray, rayEnemy_t* enemy);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Initialize a slime
 *
 * @param ray The whole game state
 * @param e The slime to initialize
 */
void rayInitEnemySlime(ray_t* ray, rayEnemy_t* e)
{
    // Slime has 3hp to not die
    e->health = 3;

    // Allocate state for this enemy
    e->state         = heap_caps_calloc(1, sizeof(slimeState_t), MALLOC_CAP_8BIT);
    slimeState_t* ns = e->state;

    // Load bullet textures
    loadTexture(ray, OBJ_BULLET_SHIELD_0_WSG, OBJ_BULLET_SHIELD_0);
    loadTexture(ray, OBJ_BULLET_SHIELD_1_WSG, OBJ_BULLET_SHIELD_1);
    loadTexture(ray, OBJ_BULLET_SHIELD_2_WSG, OBJ_BULLET_SHIELD_2);
    loadTexture(ray, OBJ_BULLET_SHIELD_3_WSG, OBJ_BULLET_SHIELD_3);

    // Load enemy textures
    ns->sprites[0] = loadTexture(ray, OBJ_ENEMY_SLIME_000_WSG, OBJ_ENEMY_SLIME);
    ns->sprites[1] = loadTexture(ray, OBJ_ENEMY_SLIME_001_WSG, EMPTY);
    ns->sprites[2] = loadTexture(ray, OBJ_ENEMY_SLIME_002_WSG, EMPTY);

    // Start as a not box
    ns->spriteIdx = 0;
    e->c.sprite   = ns->sprites[ns->spriteIdx];
    e->portrait   = ns->sprites[0];

    ns->state      = TQ_EN_SLIME_ST_IDLE;
    ns->stateTimer = 3000000;

    // Set function pointers
    e->mainFn           = rayEnemySlimeMain;
    e->collisionFn      = rayEnemySlimeCheckPlayerCollision;
    e->getShotFn        = rayEnemySlimeGetShot;
    e->dropAfterDeathFn = rayEnemyStandardItemDrop;

}

/**
 * @brief Pick a new direction for the slime to travel, adjusting direction and sprite rotation
 *
 * @param enemy The slime which is picking a new direction to travel
 */
static void rayEnemySlimePickDirection(rayEnemy_t* enemy)
{
    slimeState_t* state = enemy->state;

    // Pick a random cardinal direction
    state->dir.x            = 0;
    state->dir.y            = 0;

    switch (esp_random() & 0x03)
    {
        case 0x00:
        {
            state->dir.x            = TO_FX(1);
            break;
        }
        case 0x01:
        {
            state->dir.x            = -TO_FX(1);
            break;
        }
        case 0x02:
        {
            state->dir.y            = TO_FX(1);
            break;
        }
        case 0x03:
        {
            state->dir.y            = -TO_FX(1);
            break;
        }
    }
}

void rayEnemySlimeShoot(ray_t* ray, rayEnemy_t* enemy)
{
    // Find the direction from the turret to the player
    vec_q24_8 dirToPlayer;
    dirToPlayer.x = ray->p.posX - enemy->c.posX;
    dirToPlayer.y = ray->p.posY - enemy->c.posY;
    fastNormVec(&dirToPlayer.x, &dirToPlayer.y);

    // Scale to 3/8 speed
    dirToPlayer.x = (3 * dirToPlayer.x) / 8;
    dirToPlayer.y = (3 * dirToPlayer.y) / 8;

    // Shoot a bullet
    rayCreateBullet(ray,                                      //
                    OBJ_BULLET_SHIELD_0 + (esp_random() % 4), // Type
                    enemy->c.posX, enemy->c.posY,             // Position
                    dirToPlayer.x, dirToPlayer.y,             // Velocity
                    0, 0,                                     // Acceleration
                    -1, false);
}

/**
 * @brief Main loop for the Slime enemy. Handles movement logic.
 *
 * @param ray The whole game state
 * @param enemy The Slime enemy
 * @param elapsedUs The time since this function was last called
 * @return true if this enemy is dead (after any death animations), false if it is alive
 */
bool rayEnemySlimeMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs)
{
    // Return if dead for cleanup
    if (enemy->health <= 0)
    {
        return true;
    }

    // Casted pointer for convenience
    slimeState_t* state = enemy->state;

    // Run animation for chomping
    /*RUN_TIMER_EVERY(state->animTimer, 100000, elapsedUs, {
        if (1 == state->spriteIdx)
        {
            state->spriteIdx = 2;
            enemy->c.sprite  = state->sprites[state->spriteIdx];
        }
        else if (2 == state->spriteIdx)
        {
            state->spriteIdx = 1;
            enemy->c.sprite  = state->sprites[state->spriteIdx];
        }
    });*/

    switch (state->state)
    {
        case TQ_EN_SLIME_ST_IDLE:
        default:
        {
            enemy->c.spriteRotation = 0;
            state->vel.x            = 0;
            state->vel.y            = 0;

            state->stateTimer -= elapsedUs;
            if (state->stateTimer < 0)
            {
                state->state      = TQ_EN_SLIME_ST_MOVING;
                state->stateTimer = 500000;

                rayEnemySlimePickDirection(enemy);
                state->vel = fpvMulSc(state->dir, TO_FX_FRAC(4, 3));
            }

            RUN_TIMER_EVERY(state->animTimer, (state->stateTimer > 250000) ? 250000 : 8000, elapsedUs, {
                state->spriteIdx = (state->spriteIdx+1 & 0b1);
                enemy->c.sprite  = state->sprites[state->spriteIdx];
            });

            break;
        }
        case TQ_EN_SLIME_ST_MOVING:
        {
            state->stateTimer -= elapsedUs;
            if (state->stateTimer < 0)
            {
                state->state      = TQ_EN_SLIME_ST_IDLE;
                state->stateTimer = 2000000 + ((esp_random() & 0b11) * 500000);
            }

            RUN_TIMER_EVERY(state->animTimer, 100000, elapsedUs, {
                state->spriteIdx = (state->spriteIdx+1 & 0b1);
                enemy->c.sprite  = state->sprites[state->spriteIdx];
            });

            break;
        }
        case TQ_EN_SLIME_ST_STUNNED:
        {
            enemy->c.spriteRotation = 0;
            state->vel.x            = 0;
            state->vel.y            = 0;

            if(state->spriteIdx != 2)
            {
                state->spriteIdx = 2;
                enemy->c.sprite  = state->sprites[state->spriteIdx];
            }

            state->stateTimer -= elapsedUs;
            if (state->stateTimer < 0)
            {
                state->state      = TQ_EN_SLIME_ST_IDLE;
                state->stateTimer = 1000000;
            }
            
            break;
        }
        case TQ_EN_SLIME_ST_BUMPED:
        {
            state->stateTimer -= elapsedUs;

            if (state->stateTimer <= 0)
            {
                state->state = TQ_EN_SLIME_ST_IDLE;
                state->stateTimer = 50000;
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
        switch(state->state)
        {
            case TQ_EN_SLIME_ST_MOVING:
                state->state      = TQ_EN_SLIME_ST_IDLE;
                state->stateTimer = 300000;
                break;
            default:
                state->vel.x = -state->vel.x;
                state->vel.y = -state->vel.y;
                break;
        }
        
    }

    // Not dead yet!
    return false;
}

/**
 * @brief Function to check if the slime collides with the player
 * Touching the slime damages and bumps the player
 *
 * @param ray The whole game state
 * @param enemy The slime to check for collisions
 * @param player The player to check for collisions
 * @param deltaX The X distance the player is trying to move
 * @param deltaY The Y distance the player is trying to move
 */
void rayEnemySlimeCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t player, q24_8* deltaX, q24_8* deltaY)
{
    slimeState_t* state = enemy->state;

    if (ray->ps.jumpPos && ray->ps.jumpPos > -64 && ray->ps.jumpVel > 0)
    {
        // Check if there's a bounding box intersection
        rectangle_t enemyBB = rayGetObjBB(&enemy->c);
        if (rectRectIntersection(player, enemyBB, NULL))
        {
            if(state->state != TQ_EN_SLIME_ST_STUNNED)
            {
                state->state = TQ_EN_SLIME_ST_STUNNED;
                state->stateTimer = 3000000;
            }
            else
            {
                state->stateTimer += 500000;
            }

            ray->ps.jumpVel =  -TO_FX_FRAC(2, 8);
            ray->ps.vel.x = ray->p.posX - enemy->c.posX;
            ray->ps.vel.y = ray->p.posY - enemy->c.posY;
            fastNormVec(&ray->ps.vel.x, &ray->ps.vel.y);

            // Bump player for 250ms
            ray->ps.bumpTimer = 250000;
        }
    } 
    else if (state->state < TQ_EN_SLIME_ST_STUNNED /* IDLE or MOVING only*/ && enemy->iFrameTimer <= 0)
    {
        checkPlayerEnemyStandardCollision(ray, enemy, player, deltaX, deltaY);
    }

    
}

/**
 * @brief This function is called when the slime is hit
 *
 * @param ray The whole game state
 * @param enemy The enemy which was shot
 * @param bullet OBJ_BULLET_ARROW, OBJ_BULLET_BOMB, OBJ_BULLET_BOOMERANG, or OBJ_BULLET_SWORD
 */
void rayEnemySlimeGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet)
{
    // Convenience pointer
    slimeState_t* state = enemy->state;

    switch (bullet)
    {
        case OBJ_BULLET_SWORD:
        {
            // Give the slime a bump away from the player
            state->vel.x = enemy->c.posX - ray->p.posX;
            state->vel.y = enemy->c.posY - ray->p.posY;
            fastNormVec(&state->vel.x, &state->vel.y);
            
            if (state->state != TQ_EN_SLIME_ST_STUNNED)
            {
                // Give the player a bump away from the enemy
                ray->ps.vel.x = ray->p.posX - enemy->c.posX;
                ray->ps.vel.y = ray->p.posY - enemy->c.posY;
                fastNormVec(&ray->ps.vel.x, &ray->ps.vel.y);

                // Bump player for 500ms
                ray->ps.bumpTimer = 500000;
            }
            else if (enemy->iFrameTimer <= 0)
            {
                enemy->health--;
                enemy->iFrameTimer = ENEMY_DEFAULT_IFRAMES_US;

                state->state      = TQ_EN_SLIME_ST_BUMPED;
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
        case OBJ_BULLET_SHIELD_0:
        case OBJ_BULLET_SHIELD_1:
        case OBJ_BULLET_SHIELD_2:
        case OBJ_BULLET_SHIELD_3:
        {
            enemy->health--;
            enemy->iFrameTimer = ENEMY_DEFAULT_IFRAMES_US;

            state->state      = TQ_EN_SLIME_ST_BUMPED;
            state->stateTimer = 250000;
            break;
        }
        default:
        {
            return;
        }
    }
}
