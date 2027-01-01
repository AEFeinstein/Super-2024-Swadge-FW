//==============================================================================
// Includes
//==============================================================================

#include "ray_script.h"
#include "ray_cutscene.h"
#include "ray_enemy.h"

#include "ray_enemy_bat.h"
#include "ray_enemy_box.h"
#include "ray_enemy_caromedary.h"
#include "ray_enemy_grunt.h"
#include "ray_enemy_guard.h"
#include "ray_enemy_hank.h"
#include "ray_enemy_hyut.h"
#include "ray_enemy_ninja.h"
#include "ray_enemy_npc.h"
#include "ray_enemy_rocklion.h"
#include "ray_enemy_slime.h"
#include "ray_enemy_target.h"
#include "ray_enemy_turret.h"
#include "ray_enemy_turtle.h"
#include "ray_enemy_wizard.h"

//==============================================================================
// Function Prototypes
//==============================================================================

static bool animateEnemy(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Create an enemy
 *
 * @param ray The entire game state
 * @param type The type of enemy to spawn
 * @param id The ID for this enemy
 * @param x The X position for this enemy
 * @param y The Y position for this enemy
 */
void rayCreateEnemy(ray_t* ray, rayMapCellType_t type, int32_t id, q24_8 x, q24_8 y)
{
    // Allocate the enemy
    rayEnemy_t* newObj = (rayEnemy_t*)heap_caps_calloc(1, sizeof(rayEnemy_t), MALLOC_CAP_SPIRAM);

    // Set type and ID first
    newObj->c.type = type;
    newObj->c.id   = id;

    // Set initial common state
    newObj->c.posX = x;
    newObj->c.posY = y;
    // Don't set radius
    newObj->c.spriteMirrored = false;
    newObj->c.spriteRotation = 0;
    newObj->c.solidColor     = cTransparent;

    switch (type)
    {
        case OBJ_ENEMY_BOX:
        {
            rayInitEnemyBox(ray, newObj);
            break;
        }
        case OBJ_ENEMY_ELEPHANT:
        {
            rayInitEnemyGrunt(ray, newObj);
            break;
        }
        case OBJ_ENEMY_BANANAROK:
        {
            rayInitEnemyTurret(ray, newObj);
            break;
        }
        case OBJ_ENEMY_NPC_FAIRY_KAITIE:
        case OBJ_ENEMY_NPC_FAIRY_SABLE:
        case OBJ_ENEMY_NPC_FAIRY_BEAN:
        case OBJ_ENEMY_NPC_FAIRY_DACC:
        case OBJ_ENEMY_NPC_FAIRY_KIKI:
        case OBJ_ENEMY_NPC_FAIRY_BOUBA:
        case OBJ_ENEMY_NPC_FAIRY_BARRY:
        case OBJ_ENEMY_NPC_GREAT_DEJAY_TREE:
        case OBJ_ENEMY_NPC_LOOT:
        case OBJ_ENEMY_NPC_DORIA:
        case OBJ_ENEMY_NPC_KING_DONUT:
        case OBJ_ENEMY_NPC_MEGA_PULSE:
        case OBJ_ENEMY_NPC_CHO:
        case OBJ_ENEMY_NPC_TRASH_MAN:
        case OBJ_ENEMY_NPC_EMBER_DEMON:
        case OBJ_ENEMY_NPC_THE_MAYOR:
        case OBJ_ENEMY_NPC_FREDWARD:
        case OBJ_ENEMY_NPC_FAIRY_TOMI:
        {
            if (false == rayInitEnemyNpc(ray, newObj, type, id))
            {
                // Don't spawn this NPC
                heap_caps_free(newObj);
                return;
            }
            break;
        }
        case OBJ_ENEMY_NPC_HYUT:
        {
            // Always spawn as a normal NPC in the Shrine
            if (13 == ray->p.mapId)
            {
                if (false == rayInitEnemyNpc(ray, newObj, type, id))
                {
                    // Don't spawn this NPC
                    heap_caps_free(newObj);
                    return;
                }
            }
            // Need to have visited the DJ Tree and not have the Ewi yet to spawn Hyut
            else if ((ray->p.cutsceneViewed & TQS_DJ_TREE_1) && !ray->p.i.haveEwiOfTime)
            {
                rayInitEnemyHyut(ray, newObj);
            }
            else
            {
                // Hyut already in the party or not ready yet, don't spawn
                heap_caps_free(newObj);
                // And open all doors. Warning, the map may be partially loaded
                // so make sure any doors you want open come before Hyut
                hyutOpenDoors(ray);
                return;
            }
            break;
        }
        case OBJ_ENEMY_GOOSE:
        {
            rayInitEnemyGuard(ray, newObj);
            break;
        }
        case OBJ_ENEMY_NINJA:
        {
            rayInitEnemyNinja(ray, newObj);
            break;
        }
        case OBJ_ENEMY_BAT:
        {
            rayInitEnemyBat(ray, newObj);
            break;
        }
        case OBJ_ENEMY_OWL:
        {
            rayInitEnemyWizard(ray, newObj);
            break;
        }
        case OBJ_ENEMY_SLIME:
        {
            rayInitEnemySlime(ray, newObj);
            break;
        }
        case OBJ_ENEMY_TURTLE:
        {
            rayInitEnemyTurtle(ray, newObj);
            break;
        }
        case OBJ_ENEMY_ROCKLION:
        {
            rayInitEnemyRocklion(ray, newObj);
            break;
        }
        case OBJ_ENEMY_CAMEL:
        {
            rayInitEnemyCaromedary(ray, newObj);
            break;
        }
        case OBJ_ENEMY_HANK:
        {
            rayInitEnemyHank(ray, newObj);
            break;
        }
        case OBJ_ENEMY_TARGET:
        {
            rayInitEnemyTarget(ray, newObj);
            break;
        }
        default:
        {
            // Unknown enemy
            heap_caps_free(newObj);
            return;
        }
    }

    // Set bounding box based on assigned sprite
    newObj->c.bound.box.w = TO_FX_FRAC(newObj->c.sprite->w, CELL_SIZE);
    newObj->c.bound.box.h = TO_FX_FRAC(newObj->c.sprite->h, CELL_SIZE);

    // Add it to the linked list
    push(&ray->enemies, newObj);
}

/**
 * @brief Run timers for enemies, which include AI, movement, and animation
 *
 * @param ray The entire game state
 * @param elapsedUs The elapsed time since this function was last called
 */
void rayEnemiesMoveAnimate(ray_t* ray, uint32_t elapsedUs)
{
    // Iterate over the linked list
    node_t* currentNode = ray->enemies.first;
    while (currentNode != NULL)
    {
        // Get a pointer from the linked list
        rayEnemy_t* enemy = ((rayEnemy_t*)currentNode->val);

        if (animateEnemy(ray, enemy, elapsedUs))
        {
            // save the next node
            node_t* nextNode = currentNode->next;

            // Play SFX
            globalMidiPlayerPlaySong(&ray->sfx_e_dead, MIDI_SFX);

            // Maybe create an item after death
            rayMapCellType_t dropType = enemyDropAfterDeath(enemy);
            switch (dropType)
            {
                case OBJ_ITEM_EWI ... OBJ_ITEM_START_POINT:
                {
                    rayCreateCommonObj(ray, dropType, 0x100, enemy->c.posX, enemy->c.posY);
                    break;
                }
                default:
                {
                    break;
                }
            }

            // If this script will spawn enemies in a dungeon, it will also free this enemy first
            checkScriptKill(ray, enemy->c.id, enemy->portrait);

            // Unlink and free if not already freed by a script
            if (nodeInList(&ray->enemies, currentNode))
            {
                removeEntry(&ray->enemies, currentNode);
                if (enemy->state)
                {
                    heap_caps_free(enemy->state);
                }
                heap_caps_free(enemy);
            }
            else
            {
                // The script modified ray->enemies, so iterating the list is no longer safe
                return;
            }

            // Set the next node
            currentNode = nextNode;
        }
        else
        {
            // Iterate to the next node
            currentNode = currentNode->next;
        }
    }
}

/**
 * @brief This is called when an enemy is shot. It adds damage based on bullet type, checks scripts, and handles freeing
 * defeated enemies
 *
 * @param ray The entire game state
 * @param enemy The enemy which was shot
 * @param bullet The type of bullet it was shot by
 */
bool rayEnemyGetShot(ray_t* ray, rayEnemy_t* enemy, rayMapCellType_t bullet, rayBullet_t* bData)
{
    if (enemy->iFrameTimer <= 0 && enemy->getShotFn)
    {
        bool wasShot = enemy->getShotFn(ray, enemy, bullet, bData);
        if (wasShot)
        {
            globalMidiPlayerPlaySong(&ray->sfx_e_damage, MIDI_SFX);
        }
        return wasShot;
    }
    return false;
}

/**
 * @brief Animate a single enemy
 *
 * @param ray The entire game state
 * @param enemy The enemy to animate
 * @param elapsedUs The elapsed time since this function was last called
 * @return True if the enemy died, false if not
 */
static bool animateEnemy(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs)
{
    if (enemy->iFrameTimer > 0)
    {
        enemy->c.solidColor = ((6 * enemy->iFrameTimer) / ENEMY_DEFAULT_IFRAMES_US) & 0x01 ? c111 : c444;
        enemy->iFrameTimer -= elapsedUs;
    }
    else
    {
        enemy->c.solidColor = cTransparent;
    }

    if (enemy->mainFn)
    {
        return enemy->mainFn(ray, enemy, elapsedUs);
    }
    return false;
}

/**
 * @brief Check if an item should be created after an enemy dies
 *
 * @param ray The entire game state
 * @param enemy The enemy which died
 * @return The item to drop, or EMPTY
 */
rayMapCellType_t enemyDropAfterDeath(rayEnemy_t* enemy)
{
    if (enemy->dropAfterDeathFn)
    {
        return enemy->dropAfterDeathFn();
    }
    return EMPTY;
}

/**
 * @brief Check for collisions between the given enemy and player.
 * Sometimes collisions cause damage.
 * Sometimes the enemy is immovable and stops the player.
 * Sometimes the player pushes the enemy
 *
 * @param ray The entire game state
 * @param enemy The enemy to check for collisions with
 * @param playerInitial The initial position of the player to check
 * @param player The player position after moving to check for collisions
 * @param deltaX The X distance the player is trying to move. May be set to 0 if the enemy is immovable.
 * @param deltaY The Y distance the player is trying to move. May be set to 0 if the enemy is immovable.
 */
void rayEnemyCheckCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial, rectangle_t player, q24_8* deltaX,
                            q24_8* deltaY)
{
    if (enemy->collisionFn)
    {
        enemy->collisionFn(ray, enemy, playerInitial, player, deltaX, deltaY);
    }
}

/**
 * @brief Standard function for heart and mpoint drops
 *
 * @param ray The entire game state
 * @return rayMapCellType_t The item to drop, or EMPTY
 */
rayMapCellType_t rayEnemyStandardItemDrop(void)
{
    switch ((uint8_t)(esp_random() & 0xFF))
    {
        case 0 ... 46:
        {
            // 18.5% chance of 1 mpoint
            return OBJ_ITEM_MPOINT_1;
        }
        case 47 ... 55:
        {
            // 3.7% chance of 5 mpoint
            return OBJ_ITEM_MPOINT_5;
        }
        case 56 ... 60:
        {
            // 1.9% chance of 10 mpoint
            return OBJ_ITEM_MPOINT_10;
        }
        case 61 ... 62:
        {
            // 0.9% chance of 20 mpoint
            return OBJ_ITEM_MPOINT_20;
        }
        case 63 ... 127:
        {
            // 25% chance of heart
            return OBJ_ITEM_HEART;
        }
        default:
        {
            // 50% chance of nothing
            return EMPTY;
        }
    }
}
