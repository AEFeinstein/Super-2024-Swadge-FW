//==============================================================================
// Includes
//==============================================================================

#include "macros.h"
#include "ray_enemy.h"
#include "ray_enemy_hank.h"
#include "ray_enemy_npc.h"
#include "2d_renderer.h"

//==============================================================================
// Defines
//==============================================================================

#define FLIGHT_TRANSITION_US   1000000
#define FLIGHT_TRANSITION_DIST TO_FX(2)

#define NUM_SUMMONS      3
#define SUMMON_PERIOD_US 2000000
#define SUMMON_TIME_US   (NUM_SUMMONS * SUMMON_PERIOD_US)

//==============================================================================
// Enums
//==============================================================================

typedef enum
{
    HANK_SUMMONING,
    HANK_TAKING_OFF,
    HANK_FLYING,
    HANK_LANDING,
} hankState_t;

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    hankState_t state;  ///< What Hank is currently doing
    int32_t stateTimer; ///< A timer to move to the next state
    vec_t dir;          ///< Direction modifier, either 1 or -1

    int32_t yAngle;      ///< The angle used for sinusoidal flight movement
    int32_t yAngleTimer; ///< A timer for yAngle

    int32_t initialShadowOffset; ///< The initial offset of the shadow, to determine size
    int32_t shadowOffset;        ///< An offset to draw Hank's shadow when flying

    wsg_t* summonSprites[3];  ///< Sprites while Hank is summoning
    wsg_t* flySprites[3];     ///< Sprites while Hank is flying
    wsg_t* takeoffLandSprite; ///< Sprite while Hank is transitioning
    int32_t animTimer;        ///< Timer to animate sprites
    int32_t animCycleIdx;     ///< Index into the walk cycle for animation

    int32_t summonTimer;      ///< A timer to summon enemies
    int32_t summonPatternIdx; ///< The summon pattern to use
    int32_t summonIdx;        ///< The enemy within the pattern to summon
} hankData_t;

//==============================================================================
// Const data
//==============================================================================

static const rayMapCellType_t summonPattern[][NUM_SUMMONS] = {
    {
        OBJ_ENEMY_SLIME,
        OBJ_ENEMY_CAMEL,
        OBJ_ENEMY_GOOSE,
    },
    {
        OBJ_ENEMY_TARGET,
        OBJ_ENEMY_OWL,
        OBJ_ENEMY_ELEPHANT,
    },
    {
        OBJ_ENEMY_BANANAROK,
        OBJ_ENEMY_GOOSE,
        OBJ_ENEMY_BAT,
    },
    {
        OBJ_ENEMY_TURTLE,
        OBJ_ENEMY_ELEPHANT,
        OBJ_ENEMY_CAMEL,
    },
    {
        OBJ_ENEMY_ROCKLION,
        OBJ_ENEMY_BAT,
        OBJ_ENEMY_OWL,
    },
};

//==============================================================================
// Function Declarations
//==============================================================================

static bool rayEnemyHankMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs);
static void rayEnemyHankCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial,
                                             rectangle_t player, q24_8* deltaX, q24_8* deltaY);
static bool rayEnemyHankGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Initialize a hank
 *
 * @param ray The whole game state
 * @param e The hank to initialize
 */
void rayInitEnemyHank(ray_t* ray, rayEnemy_t* e)
{
    e->health = 7 * // You can get about seven sword hits in per summon pattern
                2 * // Each sword hit does two damage
                4;  // Hank starts on the ground, so make the player go through three spawn cycles total

    // Allocate state for this enemy
    e->state = heap_caps_calloc(1, sizeof(hankData_t), MALLOC_CAP_8BIT);

    hankData_t* hd = e->state;

    // Load sprites
    hd->takeoffLandSprite = loadTexture(ray, OBJ_ENEMY_HANK_WSG, OBJ_ENEMY_HANK);
    hd->summonSprites[0]  = loadTexture(ray, OBJ_ENEMY_HANK_SUMMON_0_WSG, EMPTY);
    hd->summonSprites[1]  = loadTexture(ray, OBJ_ENEMY_HANK_SUMMON_1_WSG, EMPTY);
    hd->summonSprites[2]  = loadTexture(ray, OBJ_ENEMY_HANK_SUMMON_2_WSG, EMPTY);
    hd->flySprites[0]     = loadTexture(ray, OBJ_ENEMY_HANK_FLY_0_WSG, EMPTY);
    hd->flySprites[1]     = loadTexture(ray, OBJ_ENEMY_HANK_FLY_1_WSG, EMPTY);
    hd->flySprites[2]     = loadTexture(ray, OBJ_ENEMY_HANK_FLY_2_WSG, EMPTY);

    // Set common sprites
    e->c.sprite = hd->summonSprites[0];
    e->portrait = hd->takeoffLandSprite;

    // Set initial state
    hd->state               = HANK_SUMMONING;
    hd->stateTimer          = SUMMON_TIME_US;
    hd->dir.x               = 1;
    hd->dir.y               = 1;
    hd->initialShadowOffset = ((256 * (e->c.sprite->h / 2)) / CELL_SIZE);
    hd->shadowOffset        = hd->initialShadowOffset;

    // Set function pointers
    e->mainFn           = rayEnemyHankMain;
    e->collisionFn      = rayEnemyHankCheckPlayerCollision;
    e->getShotFn        = rayEnemyHankGetShot;
    e->dropAfterDeathFn = NULL;

    // Load bullets
    loadTexture(ray, OBJ_BULLET_SHIELD_0_WSG, OBJ_BULLET_SHIELD_0);
    loadTexture(ray, OBJ_BULLET_SHIELD_1_WSG, OBJ_BULLET_SHIELD_1);
    loadTexture(ray, OBJ_BULLET_SHIELD_2_WSG, OBJ_BULLET_SHIELD_2);
    loadTexture(ray, OBJ_BULLET_SHIELD_3_WSG, OBJ_BULLET_SHIELD_3);
}

/**
 * @brief Spawn an enemy on a random tile
 *
 * @param ray The entire game state
 * @param type The type of enemy to spawn
 */
static void summonEnemy(ray_t* ray, rayMapCellType_t type)
{
    // Set up some bounding boxes
    rectangle_t pBB    = rayGetPlayerBB(ray);
    rectangle_t tileBB = {.width = TO_FX(1), .height = TO_FX(1)};
    vec_t warpTile;

    do
    {
        // Pick a random on-screen tile, excluding walls
        warpTile.x   = (ray->camera.x / CELL_SIZE) + 1 + (esp_random() % ((TFT_WIDTH / CELL_SIZE) - 2));
        warpTile.y   = (ray->camera.y / CELL_SIZE) + 1 + (esp_random() % ((TFT_HEIGHT / CELL_SIZE) - 2));
        tileBB.pos.x = warpTile.x;
        tileBB.pos.y = warpTile.y;
        // If the tile is not passable, or it intersects with the player, try again
    } while (!isPassableCell(&ray->map.tiles[warpTile.x][warpTile.y], true) || rectRectIntersection(pBB, tileBB, NULL));

    // Create an enemy on the random tile
    rayCreateEnemy(ray, type, 0, TO_FX(warpTile.x) + TO_FX_FRAC(1, 2), TO_FX(warpTile.y) + TO_FX_FRAC(1, 2));
}

/**
 * @brief Main loop for the Hank enemy. Handles movement logic.
 *
 * @param ray The whole game state
 * @param enemy The Hank enemy
 * @param elapsedUs The time since this function was last called
 * @return true if this enemy is dead (after any death animations), false if it is alive
 */
bool rayEnemyHankMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs)
{
    // Return if dead for cleanup
    if (enemy->health <= 0)
    {
        return true;
    }

    // Casted pointer for convenience
    hankData_t* hd = enemy->state;

    static const uint32_t animCycle[] = {0, 1, 2, 1};
    RUN_TIMER_EVERY(hd->animTimer, 250000, elapsedUs, {
        hd->animCycleIdx++;
        if (hd->animCycleIdx >= ARRAY_SIZE(animCycle))
        {
            hd->animCycleIdx = 0;
        }

        switch (hd->state)
        {
            case HANK_TAKING_OFF:
            case HANK_LANDING:
            {
                enemy->c.sprite = hd->takeoffLandSprite;
                break;
            }
            case HANK_SUMMONING:
            {
                enemy->c.sprite = hd->summonSprites[animCycle[hd->animCycleIdx]];
                break;
            }
            case HANK_FLYING:
            {
                enemy->c.sprite = hd->flySprites[animCycle[hd->animCycleIdx]];
                break;
            }
        }
    });

    // Run state transition timer
    bool shouldTransition = false;
    hd->stateTimer -= elapsedUs;
    if (hd->stateTimer <= 0)
    {
        shouldTransition = true;
    }

    // Potential movement vector
    vec_q24_8 delta = {
        .x = 0,
        .y = 0,
    };

    // State-specific logic
    switch (hd->state)
    {
        case HANK_SUMMONING:
        {
            // No movement

            // Spawn enemies according to the pattern
            RUN_TIMER_EVERY(hd->summonTimer, SUMMON_PERIOD_US, elapsedUs, {
                hd->summonIdx++;
                if (hd->summonIdx == ARRAY_SIZE(summonPattern[0]))
                {
                    hd->summonIdx = 0;
                }
                summonEnemy(ray, summonPattern[hd->summonPatternIdx][hd->summonIdx]);
            });

            // Transition states if the timer elapsed
            if (shouldTransition)
            {
                hd->state      = HANK_TAKING_OFF;
                hd->stateTimer = FLIGHT_TRANSITION_US;
            }
            break;
        }
        case HANK_TAKING_OFF:
        {
            // Move up
            delta.y = (elapsedUs * FLIGHT_TRANSITION_DIST) / FLIGHT_TRANSITION_US;
            delta.y *= -1;

            // Transition states if the timer elapsed
            if (shouldTransition)
            {
                // Fly for as long as there are enemies
                hd->state      = HANK_FLYING;
                hd->stateTimer = INT32_MAX;
            }
            break;
        }
        case HANK_FLYING:
        {
            // Run timer to animate flight
            RUN_TIMER_EVERY(hd->yAngleTimer, 10000, elapsedUs, {
                hd->yAngle++;
                if (360 == hd->yAngle)
                {
                    hd->yAngle = 0;
                }
            });

            // Move sinusoidally
            delta.x = 1024 * hd->dir.x;
            delta.y = getCos1024(hd->yAngle) * hd->dir.y;

            // Normalize vector and scale to half player speed
            fastNormVec(&delta.x, &delta.y);
            delta.x = (int32_t)(delta.x * elapsedUs) / (int32_t)(44000 * 10);
            delta.y = (int32_t)(delta.y * elapsedUs) / (int32_t)(44000 * 10);

            // Count non-NPC enemies
            int eCount    = 0;
            node_t* eNode = ray->enemies.first;
            while (eNode)
            {
                if (rayEnemyNpcMain != ((rayEnemy_t*)eNode->val)->mainFn)
                {
                    eCount++;
                }
                eNode = eNode->next;
            }

            // If there's one enemy left (Hank), transition
            if (1 == eCount)
            {
                hd->state      = HANK_LANDING;
                hd->stateTimer = FLIGHT_TRANSITION_US;
            }
            break;
        }
        case HANK_LANDING:
        {
            // Move down
            delta.y = (elapsedUs * FLIGHT_TRANSITION_DIST) / FLIGHT_TRANSITION_US;

            // Transition states if the timer elapsed
            if (shouldTransition)
            {
                // Spawn a bunch of bullets in a ring at Hank's feet
                rayMapCellType_t bType = OBJ_BULLET_SHIELD_0 + (esp_random() % 4);
                for (int angle = 0; angle < 360; angle += 15)
                {
                    vec_q24_8 vel = {
                        .x = getSin1024(angle),
                        .y = getCos1024(angle),
                    };
                    fastNormVec(&vel.x, &vel.y);
                    vel.x /= 4;
                    vel.y /= 4;
                    rayCreateBullet(ray, bType,                                      // type
                                    enemy->c.posX, enemy->c.posY + hd->shadowOffset, // position
                                    vel.x, vel.y,                                    // velocity
                                    0, 0,                                            // acceleration
                                    -1, false);                                      // metadata
                }
                hd->state      = HANK_SUMMONING;
                hd->stateTimer = SUMMON_TIME_US;
                hd->summonPatternIdx++;
                if (hd->summonPatternIdx >= ARRAY_SIZE(summonPattern))
                {
                    hd->summonPatternIdx = 0;
                }
            }
            break;
        }
    }

    // Only care about a one tile shape in the middle of Hank
    rectangle_t bb = {
        .pos = {
            .x = enemy->c.posX - TO_FX_FRAC(1, 2),
            .y = enemy->c.posY - TO_FX_FRAC(1, 2),
        },
        .width = TO_FX(1),
        .height = TO_FX(1),
    };

    // Move the bounding box without moving the enemy yet
    bb.pos.x += delta.x;
    bb.pos.y += delta.y;

    // Update the enemy position if it's in bounds
    vec_t collision;
    if (rayBoundingBoxFitsInMap(ray, bb, true, &collision))
    {
        // Move Hank
        enemy->c.posX += delta.x;
        enemy->c.posY += delta.y;

        // Keep track of offset for the shadow when taking off or landing
        if (HANK_TAKING_OFF == hd->state || HANK_LANDING == hd->state)
        {
            hd->shadowOffset -= delta.y;
        }
    }
    else
    {
        // Flip direction when bumping walls
        if (collision.x)
        {
            hd->dir.x *= -1;
        }
        else if (collision.y)
        {
            hd->dir.y *= -1;
        }
    }

    // Not dead yet!
    return false;
}

/**
 * @brief Function to check if the hank collides with the player
 * Touching the hank damages and bumps the player
 *
 * @param ray The whole game state
 * @param enemy The hank to check for collisions
 * @param playerInitial The initial position of the player to check
 * @param player The player position after moving to check for collisions
 * @param deltaX The X distance the player is trying to move
 * @param deltaY The Y distance the player is trying to move
 */
void rayEnemyHankCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial, rectangle_t player,
                                      q24_8* deltaX, q24_8* deltaY)
{
    hankData_t* hd    = enemy->state;
    rayObjCommon_t* c = &enemy->c;

    // Only collide when summoning, not flying
    if (HANK_SUMMONING == hd->state && rayPlayerIsHittable(ray))
    {
        rectangle_t hBB1 = {
            .pos.x  = c->posX - (c->bound.box.w / 2),
            .pos.y  = c->posY - (c->bound.box.h / 2),
            .width  = c->bound.box.w,
            .height = c->bound.box.h / 2,
        };

        rectangle_t hBB2 = {
            .pos.x  = c->posX - (c->bound.box.w / 6),
            .pos.y  = c->posY,
            .width  = c->bound.box.w / 3,
            .height = c->bound.box.h / 2,
        };

        rectangle_t pBB = rayGetPlayerBB(ray);

        if (rectRectIntersection(pBB, hBB1, NULL) || rectRectIntersection(pBB, hBB2, NULL))
        {
            // Damage the player
            if (rayPlayerDecrementHealth(ray, 1))
            {
                // Give the player a bump away from the enemy
                ray->ps.vel.x = ray->p.posX - enemy->c.posX;
                ray->ps.vel.y = ray->p.posY - enemy->c.posY;
                fastNormVec(&ray->ps.vel.x, &ray->ps.vel.y);

                // Bump for 250ms
                ray->ps.bumpTimer = 250000;
            }
        }
    }
}

/**
 * @brief This function is called when the hank is hit
 *
 * @param ray The whole game state
 * @param enemy The enemy which was shot
 * @param bullet OBJ_BULLET_ARROW, OBJ_BULLET_BOMB, OBJ_BULLET_BOOMERANG, or OBJ_BULLET_SWORD
 * @return true if the enemy was damaged, false otherwise
 */
bool rayEnemyHankGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData)
{
    hankData_t* hd = enemy->state;

    // Only get hit in the summoning state
    if (HANK_SUMMONING != hd->state)
    {
        return false;
    }

    enemy->iFrameTimer = ENEMY_DEFAULT_IFRAMES_US / 2;
    switch (bullet)
    {
        case OBJ_BULLET_SWORD:
        case OBJ_BULLET_BOMB:
        {
            // Sword and bomb hit for 2
            enemy->health -= 2;
            return true;
        }
        case OBJ_BULLET_ARROW:
        case OBJ_BULLET_BOOMERANG:
        {
            // Projectiles are kind of cheap
            enemy->health -= 1;
            return true;
        }
        case OBJ_BULLET_SHIELD_0:
        case OBJ_BULLET_SHIELD_1:
        case OBJ_BULLET_SHIELD_2:
        case OBJ_BULLET_SHIELD_3:
        {
            // Reflected bullets are harder to execute
            enemy->health -= 3;
            return true;
        }
        default:
        {
            enemy->iFrameTimer = 0;
            return false;
        }
    }
}

/**
 * @brief Draw an optional shadow when Hank is flying
 *
 * @param hank The enemy state
 * @param camX The camera's X position
 * @param camY The camera's Y position
 */
void drawHankShadow(rayEnemy_t* hank, int32_t camX, int32_t camY)
{
    // Convenience pointer
    hankData_t* hd = hank->state;

    // Must be in a flying state
    if (HANK_SUMMONING != hd->state)
    {
        // Calculate the shadow size based on height
        int32_t diff    = hd->shadowOffset - hd->initialShadowOffset;
        int32_t sWidth  = (hank->c.sprite->w * diff) / (2 * FLIGHT_TRANSITION_DIST);
        int32_t sHeight = (10 * diff) / (2 * FLIGHT_TRANSITION_DIST);
        if (sWidth < 0)
        {
            sWidth = 0;
        }
        if (sHeight < 0)
        {
            sHeight = 0;
        }

        // Draw the shadow
        drawEllipseFilled(TO_PX(hank->c.posX) - camX, TO_PX(hank->c.posY + hd->shadowOffset) - camY, sWidth, sHeight,
                          c111);
    }
}
