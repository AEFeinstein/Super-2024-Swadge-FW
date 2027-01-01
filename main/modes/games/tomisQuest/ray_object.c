//==============================================================================
// Includes
//==============================================================================

#include "geometry.h"
#include "ray_object.h"
#include "ray_tex_manager.h"
#include "ray_map.h"
#include "ray_player.h"
#include "ray_dialog.h"
#include "ray_script.h"
#include "ray_enemy.h"
#include "ray_leds.h"

//==============================================================================
// Function Prototypes
//==============================================================================

static bool objectsIntersect(const rayObjCommon_t* obj1, const rayObjCommon_t* obj2);
static void moveRayBullets(ray_t* ray, uint32_t elapsedUs);
static bool checkBgCollision(ray_t* ray, q24_8 x, q24_8 y, rayMapCellType_t oType, int32_t oId);
static circle_t rayGetObjCirc(const rayObjCommon_t* obj);

//==============================================================================
// Functions
//==============================================================================

/**
 * @brief Create a bullet with an owner, type, position, and velocity
 *
 * @param ray The entire game state
 * @param bulletType The type of bullet
 * @param posX The X position of the spawner. Bullet will be positioned slightly in front of the given position
 * @param posY The X position of the spawner. Bullet will be positioned slightly in front of the given position
 * @param velX The X velocity of the bullet
 * @param velY The Y velocity of the bullet
 * @param accX The X acceleration of the bullet
 * @param accY The Y acceleration of the bullet
 * @param fuseUs The time before the bomb explodes, in microseconds, or negative to ignore
 * @param isPlayer true if this is the player's shot, false if it is an enemy's shot
 */
void rayCreateBullet(ray_t* ray, rayMapCellType_t bulletType, q24_8 posX, q24_8 posY, q24_8 velX, q24_8 velY,
                     q24_8 accX, q24_8 accY, int32_t fuseUs, bool isPlayer)
{
    // Only create bullets of type 0 and 3
    if (bulletType == OBJ_BULLET_SHIELD_1)
    {
        bulletType = OBJ_BULLET_SHIELD_0;
    }
    else if (bulletType == OBJ_BULLET_SHIELD_2)
    {
        bulletType = OBJ_BULLET_SHIELD_3;
    }

    // Iterate over the bullet list, finding a new slot
    for (uint32_t newIdx = 0; newIdx < MAX_RAY_BULLETS; newIdx++)
    {
        // If this slot has a negative ID, use it
        if (-1 == ray->bullets[newIdx].c.id)
        {
            // Get a convenience pointer
            rayBullet_t* newBullet = &ray->bullets[newIdx];

            // Initialize the bullet
            newBullet->c.type = bulletType;
            // Bullets IDs are just if it's owned by the player or not
            newBullet->c.id = isPlayer ? 1 : 0;

            // Set the texture
            wsg_t* texture              = getTexByType(ray, bulletType);
            newBullet->c.sprite         = texture;
            newBullet->c.spriteMirrored = false;
            newBullet->c.spriteRotation = 0;
            newBullet->c.solidColor     = cTransparent;
            if (OBJ_BULLET_BOMB == bulletType)
            {
                // Bombs start with a negative radius to not collide with enemies
                newBullet->c.bound.radius = -1;
                // Bombs also get their own ID, tracked from the player's count
                ray->ps.swordSwingId++;
                newBullet->c.bombId = ray->ps.swordSwingId;
            }
            else
            {
                // Other radii are estimated from averaging the width and height of the sprite
                newBullet->c.bound.radius
                    = TO_FX_FRAC((newBullet->c.sprite->w + newBullet->c.sprite->h) / 4, CELL_SIZE);
            }

            // Spawn it at the given position
            newBullet->c.posX = posX;
            newBullet->c.posY = posY;

            // Set the velocity
            newBullet->velX = velX;
            newBullet->velY = velY;

            // Set the velocity
            newBullet->accX = accX;
            newBullet->accY = accY;

            // Set the fuse
            newBullet->fuseUs = fuseUs;

            // Play SFX
            switch (bulletType)
            {
                case OBJ_BULLET_BOOMERANG:
                {
                    globalMidiPlayerPlaySong(&ray->sfx_p_boomerang, MIDI_SFX);
                    raySetLedAnim(ray, TQ_LED_BOOMERANG);
                    break;
                }
                case OBJ_BULLET_ARROW:
                {
                    globalMidiPlayerPlaySong(&ray->sfx_p_arrow, MIDI_SFX);
                    raySetLedAnim(ray, TQ_LED_ARROW);
                    break;
                }
                default:
                {
                    break;
                }
            }

            // All done
            return;
        }
    }
}

/**
 * @brief Move all bullets and enemies
 *
 * @param ray The entire game state
 * @param elapsedUs The elapsed time since this function was last called
 */
void moveRayObjects(ray_t* ray, uint32_t elapsedUs)
{
    moveRayBullets(ray, elapsedUs);
    rayEnemiesMoveAnimate(ray, elapsedUs);

    // Run a timer to open or close doors every 5ms
    RUN_TIMER_EVERY(ray->doorTimer, 5000, elapsedUs, {
        // Iterate the map
        for (int32_t y = 0; y < ray->map.h; y++)
        {
            for (int32_t x = 0; x < ray->map.w; x++)
            {
                // Get a reference to this cell
                rayMapCell_t* cell = &(ray->map.tiles[x][y]);

                // If the door is opening
                if (0 < cell->openingDirection)
                {
                    // And it isn't fully open
                    if (cell->doorOpen < TO_FX(1))
                    {
                        // Open a little more
                        cell->doorOpen++;
                    }
                    else
                    {
                        // Door is fully open
                        cell->openingDirection = 0;

                        // Switch door type to unlocked for drawing during the close animation
                        cell->doorType = rayGetDefaultDoor();
                    }
                }
                // Else if the door is closing
                else if (0 > cell->openingDirection)
                {
                    // Make sure not to close on the player
                    rectangle_t doorBB;
                    doorBB.pos.x  = TO_FX(x);
                    doorBB.pos.y  = TO_FX(y);
                    doorBB.width  = TO_FX(1);
                    doorBB.height = TO_FX(1);

                    if (!rectRectIntersection(rayGetPlayerBB(ray), doorBB, NULL))
                    {
                        // Snap script locked doors shut when safe
                        if ((BG_DOOR_SCRIPT_LOCKED == cell->type) || (BG_DOOR_SCRIPT_LOCKED == cell->doorType))
                        {
                            cell->type     = BG_DOOR_SCRIPT_LOCKED;
                            cell->doorType = BG_DOOR_SCRIPT_LOCKED;
                            cell->doorOpen = 0;
                        }

                        // Close it a little more
                        if (cell->doorOpen > 0)
                        {
                            cell->doorOpen--;
                        }
                        else
                        {
                            // Door is fully closed
                            cell->openingDirection = 0;

                            // Turn FLOOR into DOOR
                            if (!CELL_IS_TYPE(cell->type, BG | DOOR))
                            {
                                cell->type     = rayGetDefaultDoor();
                                cell->doorType = cell->type;
                            }
                        }
                    }
                }
            }
        }
    });
}

/**
 * @brief Move all bullets and check for collisions with doors
 *
 * @param ray The entire game state
 * @param elapsedUs The elapsed time since this function was last called
 */
static void moveRayBullets(ray_t* ray, uint32_t elapsedUs)
{
    // For convenience
    // int32_t rayMapId = ray->p.mapId;

    // For each bullet slot
    for (uint32_t i = 0; i < MAX_RAY_BULLETS; i++)
    {
        // If a bullet is in the slot
        rayBullet_t* obj = &(ray->bullets[i]);
        if (-1 != obj->c.id)
        {
            // Save old velocity to check if the bullet stopped
            int32_t oldVelX = obj->velX;
            int32_t oldVelY = obj->velY;

            // If the boomerang is returning to the player
            if (obj->returnToPlayer)
            {
                // Point the velocity right back at the player
                obj->velX = (ray->p.posX - obj->c.posX);
                obj->velY = (ray->p.posY - obj->c.posY);
                fastNormVec(&obj->velX, &obj->velY);
                obj->velX /= 2;
                obj->velY /= 2;
            }
            else
            {
                // Update the bullet's velocity. (1 << 22) feels right
                obj->velX += (obj->accX * (int32_t)elapsedUs) / (1 << 22);
                obj->velY += (obj->accY * (int32_t)elapsedUs) / (1 << 22);

                // If the sign flipped, zero acceleration and velocity
                if ((oldVelX ^ obj->velX) < 0)
                {
                    obj->velX = 0;
                    obj->accX = 0;
                }

                if ((oldVelY ^ obj->velY) < 0)
                {
                    obj->velY = 0;
                    obj->accY = 0;
                }
            }

            // If the object stopped and there is no fuse
            if (obj->fuseUs < 0 && 0 == obj->velX && 0 == obj->velY)
            {
                // Destroy this bullet
                memset(obj, 0, sizeof(rayBullet_t));
                obj->c.id = -1;

                // Continue to the next
                continue;
            }

            // Update the bullet's position. (1 << 16) feels about right
            obj->c.posX += (obj->velX * (int32_t)elapsedUs) / (1 << 16);
            obj->c.posY += (obj->velY * (int32_t)elapsedUs) / (1 << 16);

            // Make sure the bullet is in bounds
            if (obj->c.posX < 0 || FROM_FX(obj->c.posX) >= ray->map.w || //
                obj->c.posY < 0 || FROM_FX(obj->c.posY) >= ray->map.h)
            {
                // Out of bounds, destroy this bullet
                memset(obj, 0, sizeof(rayBullet_t));
                obj->c.id = -1;
                continue;
            }

            // If there is a fuse
            if (obj->fuseUs >= 0)
            {
                // Decrement the fuse
                obj->fuseUs -= elapsedUs;

                // If the fuse elapsed
                if (obj->fuseUs < 0)
                {
                    // If this is a boomerang, return to player
                    if (OBJ_BULLET_BOOMERANG == obj->c.type)
                    {
                        obj->returnToPlayer = true;
                    }
                    // If this is a bomb, manage the explosion
                    else if (OBJ_BULLET_BOMB == obj->c.type)
                    {
                        // If the radius is negative
                        if (obj->c.bound.radius < 0)
                        {
                            // Explode by setting a positive radius
                            obj->fuseUs         = 100000;
                            obj->c.bound.radius = TO_FX(1);

                            // Play SFX
                            globalMidiPlayerPlaySong(&ray->sfx_p_bomb, MIDI_SFX);
                        }
                        else
                        {
                            // Explosion timeout, destroy this bullet
                            memset(obj, 0, sizeof(rayBullet_t));
                            obj->c.id = -1;

                            // Continue to the next
                            continue;
                        }
                    }
                }
            }

            // Run an animation timer for this bullet
            if (OBJ_BULLET_BOOMERANG == obj->c.type)
            {
                RUN_TIMER_EVERY(obj->animTimer, 1000000 / 8, elapsedUs, {
                    obj->c.spriteRotation += 90;
                    if (360 == obj->c.spriteRotation)
                    {
                        obj->c.spriteRotation = 0;
                    }
                });
            }

            if (checkBgCollision(ray, obj->c.posX, obj->c.posY, obj->c.type, obj->c.id))
            {
                // Destroy this bullet
                memset(obj, 0, sizeof(rayBullet_t));
                obj->c.id = -1;
            }

            // If this is a boomerang returning to the player, destroy it when it reaches the player
            if (OBJ_BULLET_BOOMERANG == obj->c.type && obj->returnToPlayer)
            {
                // Player cell
                vec_t pCell = {
                    .x = FROM_FX(ray->p.posX),
                    .y = FROM_FX(ray->p.posY),
                };

                // Boomerang cell
                vec_t objCell = {
                    .x = FROM_FX(obj->c.posX),
                    .y = FROM_FX(obj->c.posY),
                };

                // If they're the same cell
                if ((pCell.x == objCell.x) && (pCell.y == objCell.y))
                {
                    // Destroy this bullet
                    memset(obj, 0, sizeof(rayBullet_t));
                    obj->c.id = -1;
                }
            }
        }
    }
}

/**
 * @brief Check for collisions between an object and the background (walls and doors).
 * This checks scripts when objects hit walls, opens doors, etc.
 *
 * @param ray The entire game state
 * @param x The X location of the object
 * @param y The Y location of the object
 * @param oType The type of object
 * @param oId The object's ID
 * @return true if there was a collision, false if there wasn't
 */
static bool checkBgCollision(ray_t* ray, q24_8 x, q24_8 y, rayMapCellType_t oType, int32_t oId)
{
    // Bombs don't collide with background
    if (OBJ_BULLET_BOMB == oType)
    {
        return false;
    }

    // Get the cell the bullet is in now
    vec_t vCell = {
        .x = FROM_FX(x),
        .y = FROM_FX(y),
    };

    // Map bounds check
    if (vCell.x < 0 || vCell.x >= ray->map.w || vCell.y < 0 || vCell.y >= ray->map.h)
    {
        return false;
    }

    rayMapCell_t* cell = &ray->map.tiles[vCell.x][vCell.y];

    // If this is a sword
    if (OBJ_BULLET_SWORD == oType || OBJ_BULLET_GHOST_SWORD == oType)
    {
        // Check if this cell was hit by this swing ID before
        if (cell->swordSwingId != ray->ps.swordSwingId)
        {
            // Save ID to not double hit
            cell->swordSwingId = ray->ps.swordSwingId;
        }
        else
        {
            // Already hit, return
            return false;
        }
    }

    // If the bullet hit something (but not water)
    if ((BG_WALL_WATER != cell->type) && !isPassableCell(cell, false))
    {
        // If this is a player's bullet
        if (1 == oId)
        {
            // If it hit a wall
            if (CELL_IS_TYPE(cell->type, BG | WALL))
            {
                // Check wall scripts
                checkScriptShootWall(ray, vCell.x, vCell.y);
            }
            // If it hit a door
            else if (CELL_IS_TYPE(cell->type, BG | DOOR))
            {
                // If the door is closed
                if (0 == cell->doorOpen)
                {
                    bool opened    = false;
                    bool keyOpened = false;
                    switch (cell->type)
                    {
                        case BG_DOOR_BUSH:
                        {
                            if (OBJ_BULLET_SWORD == oType) // OBJ_BULLET_GHOST_SWORD doesn't slash bush
                            {
                                // Slash the bush by chaning the type to floor
                                cell->type            = rayGetDefaultFloor();
                                rayMapCellType_t drop = rayEnemyStandardItemDrop();
                                if (EMPTY != drop)
                                {
                                    x &= 0xFFFFFF00;
                                    y &= 0xFFFFFF00;
                                    x += TO_FX_FRAC(1, 2);
                                    y += TO_FX_FRAC(1, 2);
                                    rayCreateCommonObj(ray, drop, 0x100, x, y);
                                }
                            }
                            break;
                        }
                        case BG_DOOR_CRACK_H:
                        case BG_DOOR_CRACK_V:
                        case BG_DOOR_ROCKS:
                        case BG_DOOR_ROCKS_DUNGEON:
                        {
                            // Do nothing. Explosion radius checked against crackedWalls elsewhere
                            break;
                        }
                        case BG_DOOR_R_KEY_LOCKED:
                        case BG_DOOR_G_KEY_LOCKED:
                        case BG_DOOR_B_KEY_LOCKED:
                        case BG_DOOR_K_KEY_LOCKED:
                        {
                            if (OBJ_BULLET_SWORD == oType || OBJ_BULLET_GHOST_SWORD == oType)
                            {
                                // Check if the player has an unused key that matches
                                for (int idx = 0; idx < ARRAY_SIZE(ray->p.i.items); idx++)
                                {
                                    invItem_t* invItem = &ray->p.i.items[idx];
                                    if (invItem->occupied &&                            // Has item
                                        invItem->mapId == ray->p.mapId &&               // in this map
                                        (((invItem->type == (OBJ_ITEM_R_KEY & ID_MASK)) // And type matches the door
                                          && (BG_DOOR_R_KEY_LOCKED == cell->type))
                                         || ((invItem->type == (OBJ_ITEM_G_KEY & ID_MASK))
                                             && (BG_DOOR_G_KEY_LOCKED == cell->type))
                                         || ((invItem->type == (OBJ_ITEM_B_KEY & ID_MASK))
                                             && (BG_DOOR_B_KEY_LOCKED == cell->type))
                                         || ((invItem->type == (OBJ_ITEM_K_KEY & ID_MASK))
                                             && (BG_DOOR_K_KEY_LOCKED == cell->type)))
                                        && !invItem->keyUsed) // not used yet
                                    {
                                        // Use the key
                                        invItem->keyUsed = true;

                                        switch (cell->type)
                                        {
                                            case BG_DOOR_R_KEY_LOCKED:
                                            {
                                                ray->ps.keyMask.r_key = false;
                                                break;
                                            }
                                            case BG_DOOR_G_KEY_LOCKED:
                                            {
                                                ray->ps.keyMask.g_key = false;
                                                break;
                                            }
                                            case BG_DOOR_B_KEY_LOCKED:
                                            {
                                                ray->ps.keyMask.b_key = false;
                                                break;
                                            }
                                            case BG_DOOR_K_KEY_LOCKED:
                                            {
                                                ray->ps.keyMask.k_key = false;
                                                break;
                                            }
                                            default:
                                            {
                                                break;
                                            }
                                        }
                                        // Open the door
                                        opened    = true;
                                        keyOpened = true;
                                        break;
                                    }
                                }
                            }
                            break;
                        }
                        case BG_DOOR_DUNGEON:
                        {
                            if (OBJ_BULLET_SWORD == oType || OBJ_BULLET_GHOST_SWORD == oType)
                            {
                                opened = true;
                            }
                            break;
                        }
                        default:
                        {
                            // Not a door, somehow
                            break;
                        }
                    }

                    // If the door was opened
                    if (opened)
                    {
                        // Start opening the door
                        raySetDoorState(ray, vCell.x, vCell.y, true, keyOpened, keyOpened);

                        // Autosave when a key is used
                        if (keyOpened)
                        {
                            raySaveGame(ray);
                        }
                    }
                }
            }
        }

        // Hit something
        return true;
    }

    // Didn't hit something
    return false;
}

/**
 * @brief Get the bounding box for an object
 *
 * @param obj
 * @return rectangle_t
 */
rectangle_t rayGetObjBB(const rayObjCommon_t* obj)
{
    rectangle_t bb = {
        .pos.x  = obj->posX - (obj->bound.box.w / 2),
        .pos.y  = obj->posY - (obj->bound.box.h / 2),
        .width  = obj->bound.box.w,
        .height = obj->bound.box.h,
    };
    return bb;
}

/**
 * @brief Get the bounding circle for a bullet
 *
 * @param obj The bullet
 * @return A bounding circle
 */
static circle_t rayGetObjCirc(const rayObjCommon_t* obj)
{
    circle_t circ = {
        .pos.x  = obj->posX,
        .pos.y  = obj->posY,
        .radius = obj->bound.radius,
    };
    return circ;
}

/**
 * @brief Check if two ::rayObjCommon_t intersect
 *
 * @param obj1 The first rayObjCommon_t to check for intersection
 * @param obj2 The second rayObjCommon_t to check for intersection
 * @return true if they intersect, false if they do not
 */
static bool objectsIntersect(const rayObjCommon_t* obj1, const rayObjCommon_t* obj2)
{
    return rectRectIntersection(rayGetObjBB(obj1), rayGetObjBB(obj2), NULL);
}

/**
 * @brief Check for collisions between bullets, enemies, and the player
 *
 * @param ray The entire game state
 */
void checkRayCollisions(ray_t* ray)
{
    // Create a 'player' for collision comparison
    rectangle_t pbb       = rayGetPlayerBB(ray);
    rayObjCommon_t player = {
        .posX        = pbb.pos.x + (pbb.width / 2),
        .posY        = pbb.pos.y + (pbb.height / 2),
        .bound.box.w = pbb.width,
        .bound.box.h = pbb.height,
    };

    // Check if a bullet touches a player or cracked wall
    for (uint16_t bIdx = 0; bIdx < MAX_RAY_BULLETS; bIdx++)
    {
        rayBullet_t* bullet = &ray->bullets[bIdx];
        if (0 == bullet->c.id)
        {
            // An enemy's bullet
            if (circleRectIntersection(rayGetObjCirc(&bullet->c), pbb, NULL))
            {
                // Determine the damage per-bullet and if the bullet gets deleted or reflected
                int32_t dmg       = 0;
                bool deleteBullet = true;
                switch (bullet->c.type)
                {
                    case OBJ_BULLET_SHIELD_0:
                    case OBJ_BULLET_SHIELD_1:
                    case OBJ_BULLET_SHIELD_2:
                    case OBJ_BULLET_SHIELD_3:
                    {
                        // Assume 1 damage for now
                        dmg = 1;

                        // If the shield is active
                        if (ray->ps.shieldTimerUs > 0)
                        {
                            // Now that there are two types, zone 0 is bullet 0 and zone 1 is bullet 3
                            if ((0 == ray->ps.shieldZone && OBJ_BULLET_SHIELD_0 == bullet->c.type) || //
                                (1 == ray->ps.shieldZone && OBJ_BULLET_SHIELD_3 == bullet->c.type))
                            {
                                // No damage
                                dmg = 0;

                                // Don't delete bullet
                                deleteBullet = false;

                                // Reflect the bullet
                                bullet->velX = -bullet->velX;
                                bullet->velY = -bullet->velY;

                                // Player takes control of bullet
                                bullet->c.id = 1;
                            }
                            else
                            {
                                // No damage, but no reflection either
                                dmg = 0;
                            }
                        }
                        break;
                    }
                    default:
                    {
                        break;
                    }
                }

                // Player got shot, apply damage
                rayPlayerDecrementHealth(ray, dmg);

                if (deleteBullet)
                {
                    // De-allocate the bullet
                    memset(bullet, 0, sizeof(rayBullet_t));
                    bullet->c.id = -1;
                }
            }
        }
        else if (OBJ_BULLET_BOMB == bullet->c.type && bullet->c.bound.radius > 0) // Player's exploded bomb
        {
            raySetLedAnim(ray, TQ_LED_BOMB);

            // Make a circle for the explosion
            circle_t bomb = rayGetObjCirc(&bullet->c);

            // Iterate through cracked walls
            node_t* cNode = ray->map.crackedWalls.first;
            while (cNode)
            {
                uint16_t wallX     = (((intptr_t)cNode->val) >> 16) & 0xFFFF;
                uint16_t wallY     = ((intptr_t)cNode->val) & 0xFFFF;
                rayMapCell_t* cell = &ray->map.tiles[wallX][wallY];

                // Make a rectangle for the wall
                rectangle_t wall = {
                    .pos = {
                        .x = TO_FX(wallX),
                        .y = TO_FX(wallY),
                    },
                    .height = TO_FX(1),
                    .width = TO_FX(1),
                };

                // If the explosion intersects the wall
                if (circleRectIntersection(bomb, wall, NULL))
                {
                    // open the door by changing the floor type
                    cell->type = rayGetDefaultFloor();

                    // Remove this address from the list
                    node_t* next = cNode->next;
                    removeEntry(&ray->map.crackedWalls, cNode);
                    cNode = next;
                }
                else
                {
                    // Iterate normally
                    cNode = cNode->next;
                }
            }
        }
    }

    // Check if the player touches an item
    node_t* currentNode = ray->items.first;
    while (currentNode != NULL)
    {
        // Get a pointer from the linked list
        rayObjCommon_t* item = ((rayObjCommon_t*)currentNode->val);

        node_t* toRemove = NULL;
        // Check intersection
        if (objectsIntersect(&player, item))
        {
            // Touch the item
            rayPlayerTouchItem(ray, item, ray->p.mapId);
            // Check scripts
            if (checkScriptGet(ray, item->id, item->sprite) && !nodeInList(&ray->items, currentNode))
            {
                // Script executed and the node was removed from the list
                // It is no longer safe to iterate, and we don't have to worry about removing the node
                // More checks can happen next frame
                break;
            }

            // Mark this item for removal
            toRemove = currentNode;
        }

        // Iterate to the next node
        currentNode = currentNode->next;

        // If the prior node should be removed
        if (toRemove)
        {
            // Free the item
            heap_caps_free(item);
            // Remove it from the list
            removeEntry(&ray->items, toRemove);
        }
    }

    // Get a sword line segment
    line_t sword        = rayGetSwordLineSegment(ray);
    vec_t swordMidpoint = divVec2d(addVec2d(sword.p1, sword.p2), 2);

    // Only check the sword if it's active
    if (ray->ps.swordActive > 0)
    {
        rayMapCellType_t type = ray->p.i.haveEwiOfTime ? OBJ_BULLET_SWORD : OBJ_BULLET_GHOST_SWORD;
        // Check for sword / background collisions
        checkBgCollision(ray, sword.p1.x, sword.p1.y, type, 1);
        checkBgCollision(ray, swordMidpoint.x, swordMidpoint.y, type, 1);
        checkBgCollision(ray, sword.p2.x, sword.p2.y, type, 1);
    }

    // Check if a bullet touches an enemy
    currentNode = ray->enemies.first;
    while (currentNode != NULL)
    {
        // Get a pointer from the linked list
        rayEnemy_t* enemy = ((rayEnemy_t*)currentNode->val);
        rectangle_t eRect = rayGetObjBB(currentNode->val);

        // Iterate through all bullets
        for (uint16_t bIdx = 0; bIdx < MAX_RAY_BULLETS; bIdx++)
        {
            rayBullet_t* bullet = &ray->bullets[bIdx];
            if (1 == bullet->c.id && bullet->c.bound.radius > 0)
            {
                // A player's bullet. Don't intersect unexploded bombs
                if (bullet->c.bound.radius > 0 && circleRectIntersection(rayGetObjCirc(&bullet->c), eRect, NULL))
                {
                    // Check if this bullet should intersect and/or despawn
                    bool shouldIntersect = true;
                    bool shouldDespawn   = true;
                    if (OBJ_BULLET_BOMB == bullet->c.type)
                    {
                        // Assume no intersection
                        shouldIntersect = false;
                        // Bombs time out, they don't despawn
                        shouldDespawn = false;
                        if (enemy->c.bombId != bullet->c.bombId)
                        {
                            // Intersect if the IDs don't match, then set the ID to match
                            enemy->c.bombId = bullet->c.bombId;
                            shouldIntersect = true;
                        }
                    }

                    if (shouldIntersect)
                    {
                        // Decrease HP based on the shot and enemy type
                        if (false == rayEnemyGetShot(ray, enemy, bullet->c.type, bullet))
                        {
                            shouldDespawn = false;
                        }

                        // de-spawn
                        if (shouldDespawn && bullet->fuseUs < 0)
                        {
                            // De-allocate the bullet
                            memset(bullet, 0, sizeof(rayBullet_t));
                            bullet->c.id = -1;
                        }
                    }
                }
            }
        }

        // If a sword is being swung
        if (ray->ps.swordActive > 0)
        {
            // If this enemy hasn't been hit with this slash yet
            if (enemy->c.swordSwingId != ray->ps.swordSwingId)
            {
                // Get the enemy bounding box
                // Check for a collision between bounding box and sword
                if (rectLineIntersection(rayGetObjBB(&enemy->c), sword, NULL))
                {
                    rayEnemyGetShot(ray, enemy, ray->p.i.haveEwiOfTime ? OBJ_BULLET_SWORD : OBJ_BULLET_GHOST_SWORD,
                                    NULL);
                    // Save the ID to not double-hit
                    enemy->c.swordSwingId = ray->ps.swordSwingId;
                }
            }
        }

        // Iterate to the next
        currentNode = currentNode->next;
    }

    // Check if a bullet or the player touches scenery
    currentNode = ray->scenery.first;
    while (currentNode != NULL)
    {
        // Get a pointer from the linked list
        rayObjCommon_t* scenery = ((rayObjCommon_t*)currentNode->val);
        rectangle_t sceneryBB   = rayGetObjBB(scenery);

        // Check if the player touches scenery
        if (objectsIntersect(&player, scenery))
        {
            if (checkScriptTouch(ray, scenery->id, scenery->sprite) && !nodeInList(&ray->scenery, currentNode))
            {
                // Script executed and the node was removed from the list
                // It is no longer safe to iterate
                // More checks can happen next frame
                return;
            }
        }

        // Iterate through all bullets
        for (uint16_t bIdx = 0; bIdx < MAX_RAY_BULLETS; bIdx++)
        {
            rayBullet_t* bullet = &ray->bullets[bIdx];
            if (1 == bullet->c.id)
            {
                // A player's bullet. Don't intersect unexploded bombs
                if (bullet->c.bound.radius > 0 && circleRectIntersection(rayGetObjCirc(&bullet->c), sceneryBB, NULL))
                {
                    // Save bullet type
                    rayMapCellType_t bType = bullet->c.type;

                    bool shouldIntersect = true;
                    // Let bombs time out naturally for the explosion animation
                    if (OBJ_BULLET_BOMB == bType)
                    {
                        shouldIntersect = false;
                        // Bombs set this ID to not double-hit
                        if (scenery->bombId != bullet->c.bombId)
                        {
                            scenery->bombId = bullet->c.bombId;
                            shouldIntersect = true;
                        }
                    }
                    else
                    {
                        // De-allocate the bullet
                        memset(bullet, 0, sizeof(rayBullet_t));
                        bullet->c.id = -1;
                    }

                    if (shouldIntersect)
                    {
                        // Hitting a crystal gets a jingle
                        if (OBJ_SCENERY_CRYSTAL == scenery->type)
                        {
                            globalMidiPlayerPlaySong(&ray->sfx_gem_hit, MIDI_SFX);
                        }
                        else if ((OBJ_SCENERY_STATUE == scenery->type) && (OBJ_BULLET_ARROW != bType))
                        {
                            // Statue must be hit by an arrow
                            continue;
                        }
                        else if (OBJ_SCENERY_SIGNPOST == scenery->type)
                        {
                            // Signs only work with swords
                            continue;
                        }

                        // Scenery was shot
                        if (checkScriptShootObjs(ray, scenery->id, scenery->sprite)
                            && !nodeInList(&ray->scenery, currentNode))
                        {
                            // Script executed and the node was removed from the list
                            // It is no longer safe to iterate
                            // More checks can happen next frame
                            return;
                        }
                    }
                }
            }
        }

        // If a sword is being swung
        if ((ray->ps.swordActive > 0) &&
            // and this scenery hasn't been hit with this slash yet
            (scenery->swordSwingId != ray->ps.swordSwingId) &&
            // and the sword touches scenery
            (rectLineIntersection(rayGetObjBB(scenery), sword, NULL)))
        {
            // Save the ID to not double-hit
            scenery->swordSwingId = ray->ps.swordSwingId;

            // Hitting a crystal gets a jingle
            if (OBJ_SCENERY_CRYSTAL == scenery->type)
            {
                globalMidiPlayerPlaySong(&ray->sfx_gem_hit, MIDI_SFX);
            }

            // Swords don't affect statues
            if (OBJ_SCENERY_STATUE != scenery->type)
            {
                // Check scripts
                if (checkScriptShootObjs(ray, scenery->id, scenery->sprite) && !nodeInList(&ray->scenery, currentNode))
                {
                    // Script executed and the node was removed from the list
                    // It is no longer safe to iterate
                    // More checks can happen next frame
                    return;
                }
            }
        }

        // Iterate to the next node
        currentNode = currentNode->next;
    }
}

/**
 * @brief Check if an object's bounding box fits in the map by checking if all four corners are in passable cells
 *
 * @param ray The entire game state
 * @param bb The bounding box
 * @return true if the bounding box exists entirely in passable cells, false otherwise
 */
bool rayBoundingBoxFitsInMap(ray_t* ray, rectangle_t bb, bool isEnemy, vec_t* collisionVec)
{
    // Find the cells for the four corners of the bounding box
    int32_t x1 = FROM_FX(bb.pos.x);
    int32_t x2 = FROM_FX(bb.pos.x + bb.width - 1);
    int32_t y1 = FROM_FX(bb.pos.y);
    int32_t y2 = FROM_FX(bb.pos.y + bb.height - 1);

    // Map bounds checks
    if (x1 < 0)
    {
        if (collisionVec)
        {
            collisionVec->x = 1;
            collisionVec->y = 0;
        }
        return false;
    }
    else if (y1 < 0)
    {
        if (collisionVec)
        {
            collisionVec->x = 0;
            collisionVec->y = 1;
        }
        return false;
    }
    else if (x2 >= ray->map.w)
    {
        if (collisionVec)
        {
            collisionVec->x = -1;
            collisionVec->y = 0;
        }
        return false;
    }
    else if (y2 >= ray->map.h)
    {
        if (collisionVec)
        {
            collisionVec->x = 0;
            collisionVec->y = -1;
        }
        return false;
    }

    bool blockedCells[] = {
        !isPassableCell(&ray->map.tiles[x1][y1], isEnemy), // Up left
        !isPassableCell(&ray->map.tiles[x1][y2], isEnemy), // Down left
        !isPassableCell(&ray->map.tiles[x2][y1], isEnemy), // Up Right
        !isPassableCell(&ray->map.tiles[x2][y2], isEnemy), // Down Right
    };

    if (!blockedCells[0] && !blockedCells[1] && !blockedCells[2] && !blockedCells[3])
    {
        // No blocked cells, so this fits
        return true;
    }
    else if (!collisionVec)
    {
        // No collisionVec to return, and this is blocked, so it doesn't fit
        return false;
    }
    // Check pairs of corners for the collision vector
    else if (blockedCells[0] && blockedCells[2])
    {
        // Up is blocked
        collisionVec->x = 0;
        collisionVec->y = 1;
    }
    else if (blockedCells[1] && blockedCells[3])
    {
        // Down is blocked
        collisionVec->x = 0;
        collisionVec->y = -1;
    }
    else if (blockedCells[0] && blockedCells[1])
    {
        // Left is blocked
        collisionVec->x = 1;
        collisionVec->y = 0;
    }
    else if (blockedCells[2] && blockedCells[3])
    {
        // Right is blocked
        collisionVec->x = -1;
        collisionVec->y = 0;
    }
    else
    {
        // Only one corner is blocked
        // Find the corner which is invalid
        vec_t invalidCell;
        if (blockedCells[0])
        {
            invalidCell.x = x1;
            invalidCell.y = y1;
        }
        else if (blockedCells[1])
        {
            invalidCell.x = x1;
            invalidCell.y = y2;
        }
        else if (blockedCells[2])
        {
            invalidCell.x = x2;
            invalidCell.y = y1;
        }
        else if (blockedCells[3])
        {
            invalidCell.x = x2;
            invalidCell.y = y2;
        }

        // Some corner was not valid, build a bounding box for that tile
        rectangle_t mapTile = {
            .height = TO_FX(1),
            .width = TO_FX(1),
            .pos = {
                .x = TO_FX(invalidCell.x),
                .y = TO_FX(invalidCell.y),
            },
        };

        // Do the intersection to fill collisionVec
        rectRectIntersection(bb, mapTile, collisionVec);
    }
    return false;
}

/**
 * @brief Open or close the door on the given cell
 *
 * @param ray The entire game state
 * @param x The X position of the door tile
 * @param y The Y position of the door tile
 * @param isOpening True to open the door, false to close it
 * @param setScriptOpen True to mark the door as permanently open, false to not
 * @param playSfx True to play a jingle, false to stay silent
 */
void raySetDoorState(ray_t* ray, uint32_t x, uint32_t y, bool isOpening, bool setScriptOpen, bool playSfx)
{
    // Convenience
    rayMapCell_t* dCell = &ray->map.tiles[x][y];

    // Do additional things if the door is opening
    if (isOpening)
    {
        // If opening something that isn't a door
        if (!CELL_IS_TYPE(dCell->type, BG | DOOR))
        {
            // Simply change the type and be done with it
            dCell->type = rayGetDefaultFloor();

            if (setScriptOpen)
            {
                ray->map.visitedTiles[(y * ray->map.w) + x] = SCRIPT_DOOR_OPEN;
            }
            return;
        }

        // Turn DOOR into FLOOR for drawing the background. The animated door will be in the foreground
        dCell->type = rayGetDefaultFloor();

        // Start opening if not already open
        if (dCell->doorOpen < TO_FX(1))
        {
            dCell->openingDirection = 1;

            if (setScriptOpen)
            {
                ray->map.visitedTiles[(y * ray->map.w) + x] = SCRIPT_DOOR_OPEN;

                // When opened, doors turn into default floor tiles.
                // When closed again, doors turn into default doors.
                // This keeps doors unlocked after the initial unlock.
            }

            if (playSfx)
            {
                // Play SFX
                globalMidiPlayerPlaySong(&ray->sfx_door_open, MIDI_SFX);
            }
        }
    }
    else
    {
        // If the door is partially open
        if ((0 < dCell->openingDirection) && (dCell->doorOpen > TO_FX(0)))
        {
            // Switch door type to unlocked (which usually happens when fully open)
            // so that a locked door isn't accidentally closed forever
            dCell->doorType = rayGetDefaultDoor();
        }

        // Start closing if not already closed
        if (dCell->doorOpen > TO_FX(0))
        {
            dCell->openingDirection = -1;
        }
    }

    // Also check cardinal adjacent doors
    vec_t adj[4] = {
        {.x = x - 1, .y = y},
        {.x = x + 1, .y = y},
        {.x = x, .y = y - 1},
        {.x = x, .y = y + 1},
    };

    // For each adjacent tile
    for (uint32_t i = 0; i < ARRAY_SIZE(adj); i++)
    {
        // If it's in-bounds
        if (0 <= adj[i].x && adj[i].x < ray->map.w && //
            0 <= adj[i].y && adj[i].y < ray->map.h)
        {
            // If the cell is a door
            rayMapCell_t* cell = &ray->map.tiles[adj[i].x][adj[i].y];
            if (CELL_IS_TYPE(cell->type, BG | DOOR))
            {
                if (isOpening)
                {
                    // Turn DOOR into FLOOR for drawing the background. The animated door will be in the foreground
                    cell->type = rayGetDefaultFloor();

                    // Start opening if not already open
                    if (cell->doorOpen < TO_FX(1))
                    {
                        cell->openingDirection = 1;
                        if (setScriptOpen)
                        {
                            ray->map.visitedTiles[(adj[i].y * ray->map.w) + adj[i].x] = SCRIPT_DOOR_OPEN;
                        }
                    }
                }
                else
                {
                    // If the door is partially open
                    if ((0 < cell->openingDirection) && (cell->doorOpen > TO_FX(0)))
                    {
                        // Switch door type to unlocked (which usually happens when fully open)
                        // so that a locked door isn't accidentally closed forever
                        cell->doorType = rayGetDefaultDoor();
                    }

                    // Start closing if not already closed
                    if (cell->doorOpen > TO_FX(0))
                    {
                        cell->openingDirection = -1;
                    }
                }
            }
        }
    }
}

/**
 * @brief Spawn things somewhere on the screen
 *
 * @param ray The entire game state
 * @param type The type of thing to spawn
 * @param num The number of things to spawn
 */
void raySpawnOnScreen(ray_t* ray, rayMapCellType_t type, uint16_t num)
{
    while (num--)
    {
        // Find a random passable tile on screen
        vec_t spawnTile;
        do
        {
            spawnTile.x = (ray->camera.x / CELL_SIZE) + (esp_random() % (TFT_WIDTH / CELL_SIZE));
            spawnTile.y = (ray->camera.y / CELL_SIZE) + (esp_random() % (TFT_HEIGHT / CELL_SIZE));
        } while (!isPassableCell(&ray->map.tiles[spawnTile.x][spawnTile.y], true));

        // Translate to world coordinates
        spawnTile.x = TO_FX(spawnTile.x) + TO_FX_FRAC(1, 2);
        spawnTile.y = TO_FX(spawnTile.y) + TO_FX_FRAC(1, 2);

        // Spawn the thing
        if (CELL_IS_TYPE(type, OBJ | ENEMY))
        {
            rayCreateEnemy(ray, type, 0, spawnTile.x, spawnTile.y);
        }
        else
        {
            rayCreateCommonObj(ray, type, 0, spawnTile.x, spawnTile.y);
        }
    }
}
