#include "ray_enemy_box.h"
#include "ray_object.h"
#include "ray_tex_manager.h"
#include "ray_script.h"

typedef struct
{
    int32_t fallRotationTimerUs;
    int32_t fallTimerUs;
} boxState_t;

bool rayEnemyBoxMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs);
void rayEnemyBoxCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial, rectangle_t player,
                                     q24_8* deltaX, q24_8* deltaY);

void rayInitEnemyBox(ray_t* ray, rayEnemy_t* e)
{
    // Box has one texture
    e->c.sprite = loadTexture(ray, OBJ_ENEMY_BOX_WSG, OBJ_ENEMY_BOX);
    e->portrait = e->c.sprite;

    // Box has 1hp to not die
    e->health = 1;

    // No enemy-specific state
    e->state = heap_caps_calloc(1, sizeof(boxState_t), MALLOC_CAP_8BIT);

    // Set function pointers
    e->mainFn      = rayEnemyBoxMain;
    e->collisionFn = rayEnemyBoxCheckPlayerCollision;
    e->getShotFn   = NULL;
}

bool rayEnemyBoxMain(ray_t* ray, rayEnemy_t* enemy, uint32_t elapsedUs)
{
    boxState_t* state = enemy->state;

    // Run timer while falling
    if (state->fallTimerUs)
    {
        // Decrement timer
        state->fallTimerUs -= elapsedUs;
        if (state->fallTimerUs <= 0)
        {
            // Die if timer elapsed
            enemy->health = 0;
        }

        // Run animation for sprite rotation animation
        RUN_TIMER_EVERY(state->fallRotationTimerUs, 2000000 / 30, elapsedUs, {
            enemy->c.spriteRotation += 24;
            if (enemy->c.spriteRotation >= 360)
            {
                enemy->c.spriteRotation -= 360;
            }
        });
    }

    // Return if dead or not
    return enemy->health == 0;
}

void rayEnemyBoxCheckPlayerCollision(ray_t* ray, rayEnemy_t* enemy, rectangle_t playerInitial, rectangle_t player,
                                     q24_8* deltaX, q24_8* deltaY)
{
    boxState_t* state = enemy->state;

    // Don't interact when falling
    if (state->fallTimerUs > 0)
    {
        return;
    }

    // rectangle_t bb = rayGetObjBB(&enemy->c);
    q24_8 size     = TO_FX_FRAC(1, 2);
    rectangle_t bb = {
        .pos.x  = enemy->c.posX - (size / 2),
        .pos.y  = enemy->c.posY - (size / 2),
        .width  = size,
        .height = size,
    };
    if (rectRectIntersection(player, bb, NULL))
    {
        // Only move the box when the player's movement is axis aligned
        if (((*deltaX) && !(*deltaY)) || (!(*deltaX) && (*deltaY)))
        {
            // Try moving the bounding box and check if it fits
            bb.pos.x += *deltaX;
            bb.pos.y += *deltaY;
            if (rayBoundingBoxFitsInMap(ray, bb, false, NULL))
            {
                // Check for intersections with other boxes
                node_t* eNode = ray->enemies.first;
                while (eNode)
                {
                    rayEnemy_t* otherEnemy = eNode->val;
                    // Make sure not to compare to self and only to other boxes
                    if ((otherEnemy != enemy) && (otherEnemy->c.type == OBJ_ENEMY_BOX))
                    {
                        rectangle_t otherBB = rayGetObjBB(&otherEnemy->c);
                        if (rectRectIntersection(bb, otherBB, NULL))
                        {
                            // If it doesn't fit, stop the player's movement
                            *deltaX = 0;
                            *deltaY = 0;

                            // Nothing more to do here
                            return;
                        }
                    }

                    // Iterate
                    eNode = eNode->next;
                }

                // Check if the box fell into a hole
                if (BG_FLOOR_HOLE == ray->map.tiles[FROM_FX(enemy->c.posX)][FROM_FX(enemy->c.posY)].type)
                {
                    // While it has been a faithful companion, your Companion Cube cannot accompany you
                    // through the rest of the test. If it could talk - and the Enrichment Center takes
                    // this opportunity to remind you that it cannot - it would tell you to go on without
                    // it, because it would rather die in a fire than become a burden to you.

                    // Snap to the middle of the hole
                    enemy->c.posX = TO_FX(FROM_FX(enemy->c.posX)) + TO_FX_FRAC(1, 2);
                    enemy->c.posY = TO_FX(FROM_FX(enemy->c.posY)) + TO_FX_FRAC(1, 2);

                    // Start the fall timer animation
                    state->fallTimerUs = 2000000;

                    // Return, nothing more to do
                    return;
                }
                else
                {
                    // If it fits, update the position
                    vec_t oldCell = {
                        .x = FROM_FX(enemy->c.posX),
                        .y = FROM_FX(enemy->c.posY),
                    };

                    enemy->c.posX += *deltaX;
                    enemy->c.posY += *deltaY;

                    vec_t newCell = {
                        .x = FROM_FX(enemy->c.posX),
                        .y = FROM_FX(enemy->c.posY),
                    };

                    if (oldCell.x != newCell.x || oldCell.y != newCell.y)
                    {
                        checkScriptObjEnter(ray, enemy->c.id, newCell.x, newCell.y, enemy->c.sprite);
                    }
                }
            }
            else
            {
                // If it doesn't fit, stop the player's movement
                *deltaX = 0;
                *deltaY = 0;
            }
        }
        else if (*deltaX && *deltaY)
        {
            // Stop the player from moving on diagonals
            *deltaX = 0;
            *deltaY = 0;
        }
    }
}
