//==============================================================================
// Includes
//==============================================================================

#include "ray_enemy.h"
#include "ray_enemy_turtle.h"

//==============================================================================
// Enums
//==============================================================================

typedef enum
{
    TQ_EN_TURTLE_ST_WALKING,
    TQ_EN_TURTLE_ST_CHARGING,
    TQ_EN_TURTLE_ST_ATTACKING,
    TQ_EN_TURTLE_ST_STUNNED,
    TQ_EN_TURTLE_ST_BUMPED
} turtleStateIndex_t;

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    turtleStateIndex_t state;
    int32_t stateTimer;
    int32_t stateCounter;
    vec_q24_8 dir; ///< The direction the turtle is facing
    vec_q24_8 vel; ///< The direction the turtle got bumped
    q24_8 speed;
    wsg_t* sprites[5];
    int32_t animTimer;
    int8_t spriteIdx;
} turtleState_t;

//==============================================================================
// Function Declarations
//==============================================================================

static bool rayEnemyTurtleMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs);
static void rayEnemyTurtleCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t player, q24_8* deltaX,
                                              q24_8* deltaY);
static void rayEnemyTurtleGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet);
static void rayEnemyTurtlePickDirection(ray_t* ray, rayEnemy_t* enemy);
static void rayEnemyTurtleAnimateWalking(ray_t* ray, rayEnemy_t* enemy);
static void rayEnemyTurtleShoot(ray_t* ray, rayEnemy_t* enemy);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Initialize a turtle
 *
 * @param ray The whole game state
 * @param e The turtle to initialize
 */
void rayInitEnemyTurtle(ray_t* ray, rayEnemy_t* e)
{
    // Turtle has 3hp to not die
    e->health = 3;

    // Allocate state for this enemy
    e->state         = heap_caps_calloc(1, sizeof(turtleState_t), MALLOC_CAP_8BIT);
    turtleState_t* ns = e->state;

    // Load bullet textures
    loadTexture(ray, OBJ_BULLET_SHIELD_0_WSG, OBJ_BULLET_SHIELD_0);
    loadTexture(ray, OBJ_BULLET_SHIELD_1_WSG, OBJ_BULLET_SHIELD_1);
    loadTexture(ray, OBJ_BULLET_SHIELD_2_WSG, OBJ_BULLET_SHIELD_2);
    loadTexture(ray, OBJ_BULLET_SHIELD_3_WSG, OBJ_BULLET_SHIELD_3);

    // Load enemy textures
    ns->sprites[0] = loadTexture(ray, OBJ_ENEMY_TURTLE_000_WSG, OBJ_ENEMY_TURTLE);
    ns->sprites[1] = loadTexture(ray, OBJ_ENEMY_TURTLE_001_WSG, EMPTY);
    ns->sprites[2] = loadTexture(ray, OBJ_ENEMY_TURTLE_002_WSG, EMPTY);
    ns->sprites[3] = loadTexture(ray, OBJ_ENEMY_TURTLE_003_WSG, EMPTY);
    ns->sprites[4] = loadTexture(ray, OBJ_ENEMY_TURTLE_004_WSG, EMPTY);

    // Start as a not box
    ns->spriteIdx = 0;
    e->c.sprite   = ns->sprites[ns->spriteIdx];
    e->portrait   = ns->sprites[0];

    ns->state      = TQ_EN_TURTLE_ST_WALKING;
    ns->stateTimer = 500000;
    ns->stateCounter = 0;

    rayEnemyTurtlePickDirection(ray, e);
    ns->speed = TO_FX_FRAC(1, 4);
    ns->vel = fpvMulSc(ns->dir, ns->speed);

    // Set function pointers
    e->mainFn           = rayEnemyTurtleMain;
    e->collisionFn      = rayEnemyTurtleCheckPlayerCollision;
    e->getShotFn        = rayEnemyTurtleGetShot;
    e->dropAfterDeathFn = rayEnemyStandardItemDrop;

}

/**
 * @brief Pick a new direction for the turtle to travel, adjusting direction and sprite rotation
 *
 * @param enemy The turtle which is picking a new direction to travel
 */
static void rayEnemyTurtlePickDirection(ray_t* ray, rayEnemy_t* enemy)
{
    turtleState_t* state = enemy->state;

    // Find the direction from the turtle to the player
    state->dir.x = ray->p.posX - enemy->c.posX;
    state->dir.y = ray->p.posY - enemy->c.posY;
    fastNormVec(&state->dir.x, &state->dir.y);
}

void rayEnemyTurtleAnimateWalking(ray_t* ray, rayEnemy_t* enemy)
{
    turtleState_t* state = enemy->state;
    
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
    else
    {
        state->spriteIdx = 2;
        enemy->c.sprite  = state->sprites[state->spriteIdx];
        enemy->c.spriteMirrored = !enemy->c.spriteMirrored;
    }
}

void rayEnemyTurtleShoot(ray_t* ray, rayEnemy_t* enemy)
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
 * @brief Main loop for the Turtle enemy. Handles movement logic.
 *
 * @param ray The whole game state
 * @param enemy The Turtle enemy
 * @param elapsedUs The time since this function was last called
 * @return true if this enemy is dead (after any death animations), false if it is alive
 */
bool rayEnemyTurtleMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs)
{
    // Return if dead for cleanup
    if (enemy->health <= 0)
    {
        return true;
    }

    // Casted pointer for convenience
    turtleState_t* state = enemy->state;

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
        case TQ_EN_TURTLE_ST_WALKING:
        default:
        {
            state->stateTimer -= elapsedUs;
            if (state->stateTimer < 0)
            {
                state->stateCounter++;

                if(state->stateCounter & 0b1)
                {
                    rayEnemyTurtlePickDirection(ray, enemy);
                    state->vel = fpvMulSc(state->dir, state->speed);     
                }

                if(state->stateCounter >= 10)
                {
                    state->state      = TQ_EN_TURTLE_ST_CHARGING;
                    state->stateTimer = 2000000;
                    state->stateCounter = 0;
                    break;
                }
                
                state->stateTimer = 500000;
            }

            RUN_TIMER_EVERY(state->animTimer, 250000, elapsedUs, {
                rayEnemyTurtleAnimateWalking(ray, enemy);
            });

            break;
        }
        case TQ_EN_TURTLE_ST_CHARGING:
        {
            state->vel.x            = 0;
            state->vel.y            = 0;
            state->speed            = 0;
            
            state->stateTimer -= elapsedUs;
            if (state->stateTimer < 0)
            {
                state->state      = TQ_EN_TURTLE_ST_ATTACKING;
                state->stateTimer = 500000 + ((esp_random() & 0b11) * 500000);
                rayEnemyTurtlePickDirection(ray, enemy);
                state->speed            = TO_FX_FRAC(5,2);
                state->vel = fpvMulSc(state->dir, state->speed);
            }

            RUN_TIMER_EVERY(state->animTimer, (state->stateTimer > 500000) ? 250000 : 8000, elapsedUs, {
                state->spriteIdx = 4;
                enemy->c.sprite  = state->sprites[state->spriteIdx];
                enemy->c.spriteMirrored = !enemy->c.spriteMirrored;
            });

            break;
        }
        case TQ_EN_TURTLE_ST_ATTACKING:
        {

            // if(state->speed < TO_FX(3))
            // {
            //     state->speed += TO_FX_FRAC(1,4);
            //     state->vel = fpvMulSc(state->dir, state->speed);     
            // }
            
            state->stateTimer -= elapsedUs;
            if (state->stateTimer < 0)
            {
                state->state      = TQ_EN_TURTLE_ST_WALKING;
                state->stateTimer = 500000;
                state->stateCounter = 0;
                rayEnemyTurtlePickDirection(ray, enemy);
                state->speed = TO_FX_FRAC(1, 4);
                state->vel = fpvMulSc(state->dir, state->speed);
                rayEnemyTurtleAnimateWalking(ray, enemy);
            }

            RUN_TIMER_EVERY(state->animTimer, 8000, elapsedUs, {
                state->spriteIdx = 4;
                enemy->c.sprite  = state->sprites[state->spriteIdx];
                enemy->c.spriteMirrored = !enemy->c.spriteMirrored;
            });

            break;
        }
        case TQ_EN_TURTLE_ST_STUNNED:
        {
            state->vel.x            = 0;
            state->vel.y            = 0;
            state->spriteIdx = 4;
            enemy->c.sprite  = state->sprites[state->spriteIdx];
            enemy->c.spriteRotation = 180;

            state->stateTimer -= elapsedUs;
            if (state->stateTimer < 0)
            {
                state->state      = TQ_EN_TURTLE_ST_WALKING;
                state->stateTimer = 50000;
                state->stateCounter = 9;
                rayEnemyTurtlePickDirection(ray, enemy);
                state->speed = TO_FX_FRAC(1, 4);
                state->vel = fpvMulSc(state->dir, state->speed);
                rayEnemyTurtleAnimateWalking(ray, enemy);
            }
            
            break;
        }
        case TQ_EN_TURTLE_ST_BUMPED:
        {
            state->stateTimer -= elapsedUs;

            if (state->stateTimer <= 0)
            {
                state->state      = TQ_EN_TURTLE_ST_WALKING;
                state->stateTimer = 50000;
                state->stateCounter = 9;
                rayEnemyTurtlePickDirection(ray, enemy);
                state->speed = TO_FX_FRAC(1, 4);
                state->vel = fpvMulSc(state->dir, state->speed);
                rayEnemyTurtleAnimateWalking(ray, enemy);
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
            case TQ_EN_TURTLE_ST_MOVING:
                state->state      = TQ_EN_TURTLE_ST_IDLE;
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
 * @brief Function to check if the turtle collides with the player
 * Touching the turtle damages and bumps the player
 *
 * @param ray The whole game state
 * @param enemy The turtle to check for collisions
 * @param player The player to check for collisions
 * @param deltaX The X distance the player is trying to move
 * @param deltaY The Y distance the player is trying to move
 */
void rayEnemyTurtleCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t player, q24_8* deltaX, q24_8* deltaY)
{
    turtleState_t* state = enemy->state;

   if (state->state != TQ_EN_TURTLE_ST_STUNNED && enemy->iFrameTimer <= 0)
    {
        checkPlayerEnemyStandardCollision(ray, enemy, player, deltaX, deltaY);
    }
    
}

/**
 * @brief This function is called when the turtle is hit
 *
 * @param ray The whole game state
 * @param enemy The enemy which was shot
 * @param bullet OBJ_BULLET_ARROW, OBJ_BULLET_BOMB, OBJ_BULLET_BOOMERANG, or OBJ_BULLET_SWORD
 */
void rayEnemyTurtleGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet)
{
    // Convenience pointer
    turtleState_t* state = enemy->state;

    switch (bullet)
    {
        case OBJ_BULLET_SWORD:
        {
            if (state->state != TQ_EN_TURTLE_ST_STUNNED)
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

                // Give the turtle a bump away from the player
                state->vel.x = enemy->c.posX - ray->p.posX;
                state->vel.y = enemy->c.posY - ray->p.posY;
                fastNormVec(&state->vel.x, &state->vel.y);

                state->state      = TQ_EN_TURTLE_ST_BUMPED;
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
            if(state->state != TQ_EN_TURTLE_ST_CHARGING && state->state != TQ_EN_TURTLE_ST_ATTACKING)
            {
                // Give the turtle a bump away from the player
                // state->vel.x = enemy->c.posX - ray->p.posX;
                // state->vel.y = enemy->c.posY - ray->p.posY;
                // fastNormVec(&state->vel.x, &state->vel.y);

                if(state->state != TQ_EN_TURTLE_ST_STUNNED)
                {
                    state->state      = TQ_EN_TURTLE_ST_STUNNED;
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

            state->state      = TQ_EN_TURTLE_ST_BUMPED;
            state->stateTimer = 250000;
            break;
        }
        default:
        {
            return;
        }
    }
}
