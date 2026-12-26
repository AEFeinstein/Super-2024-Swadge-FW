//==============================================================================
// Includes
//==============================================================================

#include "ray_enemy.h"
#include "ray_enemy_turret.h"

//==============================================================================
// Structs
//==============================================================================

typedef struct
{
    int32_t dirTimer; ///< A timer to randomly pick new directions to face
    wsg_t* sprites[24];
    uint32_t animTimer;
} turretState_t;

//==============================================================================
// Function Declarations
//==============================================================================

static bool rayEnemyTurretMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs);
static void rayEnemyTurretCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial,
                                               rectangle_t player, q24_8* deltaX, q24_8* deltaY);
static bool rayEnemyTurretGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Initialize a turret
 *
 * @param ray The whole game state
 * @param e The turret to initialize
 */
void rayInitEnemyTurret(ray_t* ray, rayEnemy_t* e)
{
    // Turret has 4hp
    e->health = 4;

    // Allocate state for this enemy
    e->state = heap_caps_calloc(1, sizeof(turretState_t), MALLOC_CAP_8BIT);

    turretState_t* ts = e->state;

    // Load sprites
    ts->sprites[0]  = loadTexture(ray, OBJ_ENEMY_BANANAROK_WSG, OBJ_ENEMY_BANANAROK);
    ts->sprites[1]  = loadTexture(ray, OBJ_ENEMY_BANANAROK_01_WSG, EMPTY);
    ts->sprites[2]  = loadTexture(ray, OBJ_ENEMY_BANANAROK_02_WSG, EMPTY);
    ts->sprites[3]  = loadTexture(ray, OBJ_ENEMY_BANANAROK_03_WSG, EMPTY);
    ts->sprites[4]  = loadTexture(ray, OBJ_ENEMY_BANANAROK_04_WSG, EMPTY);
    ts->sprites[5]  = loadTexture(ray, OBJ_ENEMY_BANANAROK_05_WSG, EMPTY);
    ts->sprites[6]  = loadTexture(ray, OBJ_ENEMY_BANANAROK_06_WSG, EMPTY);
    ts->sprites[7]  = loadTexture(ray, OBJ_ENEMY_BANANAROK_07_WSG, EMPTY);
    ts->sprites[8]  = loadTexture(ray, OBJ_ENEMY_BANANAROK_08_WSG, EMPTY);
    ts->sprites[9]  = loadTexture(ray, OBJ_ENEMY_BANANAROK_09_WSG, EMPTY);
    ts->sprites[10] = loadTexture(ray, OBJ_ENEMY_BANANAROK_10_WSG, EMPTY);
    ts->sprites[11] = loadTexture(ray, OBJ_ENEMY_BANANAROK_11_WSG, EMPTY);
    ts->sprites[12] = loadTexture(ray, OBJ_ENEMY_BANANAROK_12_WSG, EMPTY);
    ts->sprites[13] = loadTexture(ray, OBJ_ENEMY_BANANAROK_13_WSG, EMPTY);
    ts->sprites[14] = loadTexture(ray, OBJ_ENEMY_BANANAROK_14_WSG, EMPTY);
    ts->sprites[15] = loadTexture(ray, OBJ_ENEMY_BANANAROK_15_WSG, EMPTY);
    ts->sprites[16] = loadTexture(ray, OBJ_ENEMY_BANANAROK_16_WSG, EMPTY);
    ts->sprites[17] = loadTexture(ray, OBJ_ENEMY_BANANAROK_17_WSG, EMPTY);
    ts->sprites[18] = loadTexture(ray, OBJ_ENEMY_BANANAROK_18_WSG, EMPTY);
    ts->sprites[19] = loadTexture(ray, OBJ_ENEMY_BANANAROK_19_WSG, EMPTY);
    ts->sprites[20] = loadTexture(ray, OBJ_ENEMY_BANANAROK_20_WSG, EMPTY);
    ts->sprites[21] = loadTexture(ray, OBJ_ENEMY_BANANAROK_21_WSG, EMPTY);
    ts->sprites[22] = loadTexture(ray, OBJ_ENEMY_BANANAROK_22_WSG, EMPTY);
    ts->sprites[23] = loadTexture(ray, OBJ_ENEMY_BANANAROK_23_WSG, EMPTY);
    e->c.sprite     = ts->sprites[0];
    e->portrait     = e->c.sprite;

    // Also load bullet textures
    loadTexture(ray, OBJ_BULLET_SHIELD_0_WSG, OBJ_BULLET_SHIELD_0);
    loadTexture(ray, OBJ_BULLET_SHIELD_1_WSG, OBJ_BULLET_SHIELD_1);
    loadTexture(ray, OBJ_BULLET_SHIELD_2_WSG, OBJ_BULLET_SHIELD_2);
    loadTexture(ray, OBJ_BULLET_SHIELD_3_WSG, OBJ_BULLET_SHIELD_3);

    // Set function pointers
    e->mainFn           = rayEnemyTurretMain;
    e->collisionFn      = rayEnemyTurretCheckPlayerCollision;
    e->getShotFn        = rayEnemyTurretGetShot;
    e->dropAfterDeathFn = rayEnemyStandardItemDrop;
}

/**
 * @brief Main loop for the Turret enemy. Handles attacking logic.
 *
 * @param ray The whole game state
 * @param enemy the Turret enemy
 * @param elapsedUs The time since this function was last called
 * @return true if this enemy is dead (after any death animations), false if it is alive
 */
bool rayEnemyTurretMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs)
{
    // Return if dead for cleanup
    if (enemy->health <= 0)
    {
        return true;
    }

    // Casted pointer for convenience
    turretState_t* state = enemy->state;

    // Aim towards the player
    vec_t toPlayer = {
        .x = ray->p.posX - enemy->c.posX,
        .y = ray->p.posY - enemy->c.posY,
    };

    // Adjust the sprite to match the direction
    int32_t rotDeg = cordicAtan2(-toPlayer.x, toPlayer.y) + 8;
    int32_t rotIdx = rotDeg / 15;
    if (rotIdx >= ARRAY_SIZE(state->sprites))
    {
        rotIdx = 0;
    }
    enemy->c.sprite = state->sprites[rotIdx];

    // Shoot a random bullet towards the player every two seconds
    RUN_TIMER_EVERY(state->dirTimer, 2000000, elapsedUs, {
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
    });

    // Not dead yet!
    return false;
}

/**
 * @brief Function to check if the turret collides with the player
 * The turret is immoveable, so collisions stop player movement
 *
 * @param ray The whole game state
 * @param enemy The turret to check for collisions
 * @param playerInitial The initial position of the player to check
 * @param player The player position after moving to check for collisions
 * @param deltaX The X distance the player is trying to move
 * @param deltaY The Y distance the player is trying to move
 */
void rayEnemyTurretCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial, rectangle_t player,
                                        q24_8* deltaX, q24_8* deltaY)
{
    // Check if there's a bounding box intersection
    rectangle_t enemyBB = rayGetObjBB(&enemy->c);
    if (rectRectIntersection(player, enemyBB, NULL))
    {
        *deltaX = 0;
        *deltaY = 0;
    }
}

/**
 * @brief This function is called when the turret is hit
 *
 * @param ray The whole game state
 * @param enemy The enemy which was shot
 * @param bullet OBJ_BULLET_ARROW, OBJ_BULLET_BOMB, OBJ_BULLET_BOOMERANG, or OBJ_BULLET_SWORD
 * @return true if the enemy was damaged, false otherwise
 */
bool rayEnemyTurretGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData)
{
    switch (bullet)
    {
        case OBJ_BULLET_SHIELD_0:
        case OBJ_BULLET_SHIELD_1:
        case OBJ_BULLET_SHIELD_2:
        case OBJ_BULLET_SHIELD_3:
        {
            // Reflected bullets damage the turret
            enemy->health--;
            enemy->iFrameTimer = ENEMY_DEFAULT_IFRAMES_US;
            return true;
        }
        case OBJ_BULLET_SWORD:
        case OBJ_BULLET_ARROW:
        case OBJ_BULLET_BOMB:
        case OBJ_BULLET_BOOMERANG:
        default:
        {
            // No damage from other weapons
            return false;
        }
    }
}
