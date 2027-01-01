#include <esp_heap_caps.h>
#include "ray_script.h"
#include "ray_cutscene.h"
#include "ray_player.h"
#include "ray_map.h"
#include "ray_warp_screen.h"
#include "hdw-nvs.h"
#include "ray_credits.h"
#include "ray_pause.h"
#include "ray_tex_manager.h"
#include "ray_shop_dialog.h"
#include "ray_enemy.h"

typedef enum
{
    SCRIPT_ADVENTURE_AWAITS       = 0,
    SCRIPT_COMBAT                 = 1,
    SCRIPT_CRYPT                  = 2,
    SCRIPT_DORIAS_LULLABY_FIRST   = 3,
    SCRIPT_DORIAS_LULLABY_REPRISE = 4,
    SCRIPT_DORIAS_LULLABY_SHORT   = 5,
    SCRIPT_DORIAS_THEME           = 6,
    SCRIPT_DREAM_1                = 7,
    SCRIPT_DREAM_2                = 8,
    SCRIPT_DREAM_3                = 9,
    SCRIPT_DUNGEON_CLEAR          = 10,
    SCRIPT_DUNGEON_INTRO          = 11,
    SCRIPT_DUNGEON_LOOP_1         = 12,
    SCRIPT_DUNGEON_LOOP_2         = 13,
    SCRIPT_DUNGEON_LOOP_3         = 14,
    SCRIPT_FAIRY_GLEN             = 15,
    SCRIPT_FREDWARD               = 16,
    SCRIPT_GAYLORDIA              = 17,
    SCRIPT_GREAT_DEJAY_TREE       = 18,
    SCRIPT_GREAT_FAIRIES          = 19,
    SCRIPT_HANK_WADDLEDORF        = 20,
    SCRIPT_HYUT_ENCOUNTER         = 21,
    SCRIPT_LOOT                   = 22,
    SCRIPT_MAYORS_HOUSE           = 23,
    SCRIPT_OVERTURE               = 24,
    SCRIPT_SAINTS                 = 25,
    SCRIPT_SECLUDED_FOREST        = 26,
    TQM_DOOR_OPEN                 = 27,
    R_E_DAMAGE                    = 28,
    R_E_DEAD                      = 29,
    R_P_DAMAGE                    = 30,
    R_P_ICE                       = 31,
    R_P_MISSILE                   = 32,
    R_P_XRAY                      = 33,
    TQM_TREASURE_GET              = 34,
    R_GAME_OVER                   = 35,
    TQM_STUPEE_GET                = 36,
    TQM_HEART_GET                 = 37,
    TQM_GEM_HIT                   = 38,
} scriptBgm_t;

static bool checkScriptId(ray_t* ray, list_t* scriptList, int32_t id, wsg_t* portrait);
static bool checkScriptCell(ray_t* ray, list_t* scriptList, int32_t x, int32_t y);
static void freeScript(rayScript_t* script);

/**
 * @brief Load scripts from a map file to RAM
 *
 * @param ray The entire game state
 * @param fileData The file bytes to read
 * @param fileSize The size of the file
 * @param caps Memory allocation strategy
 */
void loadScripts(ray_t* ray, const uint8_t* fileData, uint32_t fileSize, uint32_t caps)
{
    uint32_t fileIdx = 0;

    // Read the number of scripts
    uint32_t numScripts = fileData[fileIdx++];
    // For each script
    for (int sIdx = 0; sIdx < numScripts; sIdx++)
    {
        // Read the script length (don't actually care)
        // uint8_t scriptLen = (fileData[fileIdx] << 8) | (fileData[fileIdx + 1]);
        fileIdx += 2;

        // Allocate a script
        rayScript_t* newScript = heap_caps_calloc(1, sizeof(rayScript_t), caps);

        // Scripts start as active
        newScript->isActive = true;

        // Read the if operation
        newScript->ifOp = fileData[fileIdx++];

        // Read the the args depending on the if operation
        switch (newScript->ifOp)
        {
            case SHOOT_OBJS:
            case KILL:
            case GET:
            case TOUCH:
            {
                // AND_OR
                newScript->ifArgs.idList.andOr = fileData[fileIdx++];
                // [IDs]
                newScript->ifArgs.idList.numIds = fileData[fileIdx++];
                newScript->ifArgs.idList.ids = heap_caps_calloc(newScript->ifArgs.idList.numIds, sizeof(uint8_t), caps);
                newScript->ifArgs.idList.idsTriggered
                    = heap_caps_calloc(newScript->ifArgs.idList.numIds, sizeof(bool), caps);
                for (uint8_t i = 0; i < newScript->ifArgs.idList.numIds; i++)
                {
                    newScript->ifArgs.idList.ids[i] = fileData[fileIdx++];
                }
                // ORDER
                newScript->ifArgs.idList.order = fileData[fileIdx++];
                // ONE_TIME
                newScript->ifArgs.idList.oneTime = fileData[fileIdx++];
                break;
            }
            case SHOOT_WALLS:
            case ENTER:
            {
                // AND_OR
                newScript->ifArgs.cellList.andOr = fileData[fileIdx++];
                // [CELLs]
                newScript->ifArgs.cellList.numCells = fileData[fileIdx++];
                newScript->ifArgs.cellList.cells
                    = heap_caps_calloc(newScript->ifArgs.cellList.numCells, sizeof(rayMapCoordinates_t), caps);
                newScript->ifArgs.cellList.cellsTriggered
                    = heap_caps_calloc(newScript->ifArgs.cellList.numCells, sizeof(bool), caps);
                for (uint8_t i = 0; i < newScript->ifArgs.cellList.numCells; i++)
                {
                    newScript->ifArgs.cellList.cells[i].x = fileData[fileIdx++];
                    newScript->ifArgs.cellList.cells[i].y = fileData[fileIdx++];
                }
                // ORDER
                newScript->ifArgs.cellList.order = fileData[fileIdx++];
                // ONE_TIME
                newScript->ifArgs.cellList.oneTime = fileData[fileIdx++];
                break;
            }
            case TIME_ELAPSED:
            {
                // TIME
                newScript->ifArgs.time = (fileData[fileIdx + 0] << 24) | (fileData[fileIdx + 1] << 16)
                                         | (fileData[fileIdx + 2] << 8) | (fileData[fileIdx + 3] << 0);
                fileIdx += 4;
                break;
            }
            case PLAY:
            {
                // The song played
                newScript->ifArgs.playSong.song = fileData[fileIdx++];
                // [CELLs] (should be length 2)
                newScript->ifArgs.playSong.numCells = fileData[fileIdx++];
                newScript->ifArgs.playSong.cells
                    = heap_caps_calloc(newScript->ifArgs.playSong.numCells, sizeof(rayMapCoordinates_t), caps);
                for (uint8_t i = 0; i < newScript->ifArgs.playSong.numCells; i++)
                {
                    newScript->ifArgs.playSong.cells[i].x = fileData[fileIdx++];
                    newScript->ifArgs.playSong.cells[i].y = fileData[fileIdx++];
                }
                // Order cells
                if (2 == newScript->ifArgs.playSong.numCells)
                {
                    rayMapCoordinates_t* cells = newScript->ifArgs.playSong.cells;

                    if (cells[0].x > cells[1].x)
                    {
                        uint8_t tmp = cells[0].x;
                        cells[0].x  = cells[1].x;
                        cells[1].x  = tmp;
                    }

                    if (cells[0].y > cells[1].y)
                    {
                        uint8_t tmp = cells[0].y;
                        cells[0].y  = cells[1].y;
                        cells[1].y  = tmp;
                    }
                }
                break;
            }
            case OBJ_ENTER:
            {
                // [IDs]
                newScript->ifArgs.idCellList.numIds = fileData[fileIdx++];
                newScript->ifArgs.idCellList.ids
                    = heap_caps_calloc(newScript->ifArgs.idCellList.numIds, sizeof(uint8_t), caps);
                for (uint8_t i = 0; i < newScript->ifArgs.idCellList.numIds; i++)
                {
                    newScript->ifArgs.idCellList.ids[i] = fileData[fileIdx++];
                }

                // [CELLs]
                newScript->ifArgs.idCellList.numCells = fileData[fileIdx++];
                newScript->ifArgs.idCellList.cells
                    = heap_caps_calloc(newScript->ifArgs.idCellList.numCells, sizeof(rayMapCoordinates_t), caps);
                for (uint8_t i = 0; i < newScript->ifArgs.idCellList.numCells; i++)
                {
                    newScript->ifArgs.idCellList.cells[i].x = fileData[fileIdx++];
                    newScript->ifArgs.idCellList.cells[i].y = fileData[fileIdx++];
                }

                // Allocate this list for state tracking
                newScript->ifArgs.idCellList.idsOnCells
                    = heap_caps_calloc(newScript->ifArgs.idCellList.numCells, sizeof(uint8_t), caps);

                // ONE_TIME
                newScript->ifArgs.idCellList.oneTime = fileData[fileIdx++];

                break;
            }
            case HAVE_THING:
            {
                newScript->ifArgs.haveThing.thing = fileData[fileIdx++];
                break;
            }
            case TURNTABLE:
            {
                // [IDs]
                newScript->ifArgs.turntableList.numIds = fileData[fileIdx++];
                newScript->ifArgs.turntableList.ids
                    = heap_caps_calloc(newScript->ifArgs.turntableList.numIds, sizeof(uint8_t), caps);
                for (uint8_t i = 0; i < newScript->ifArgs.turntableList.numIds; i++)
                {
                    newScript->ifArgs.turntableList.ids[i] = fileData[fileIdx++];
                }
                break;
            }
            default:
            case NUM_IF_OP_TYPES:
            {
                // Not real types
                break;
            }
        }

        // Read the then operation
        newScript->thenOp = fileData[fileIdx++];

        // Read the args depending on the then operation
        switch (newScript->thenOp)
        {
            case OPEN:
            case CLOSE:
            case LOCK:
            {
                // [CELLs]
                newScript->thenArgs.cellList.numCells = fileData[fileIdx++];
                newScript->thenArgs.cellList.cells
                    = heap_caps_calloc(newScript->thenArgs.cellList.numCells, sizeof(rayMapCoordinates_t), caps);
                for (uint8_t i = 0; i < newScript->thenArgs.cellList.numCells; i++)
                {
                    newScript->thenArgs.cellList.cells[i].x = fileData[fileIdx++];
                    newScript->thenArgs.cellList.cells[i].y = fileData[fileIdx++];
                }
                break;
            }
            case SPAWN:
            {
                // [SPAWNs]
                newScript->thenArgs.spawnList.numSpawns = fileData[fileIdx++];
                newScript->thenArgs.spawnList.spawns
                    = heap_caps_calloc(newScript->thenArgs.spawnList.numSpawns, sizeof(raySpawn_t), caps);
                for (uint8_t i = 0; i < newScript->thenArgs.spawnList.numSpawns; i++)
                {
                    newScript->thenArgs.spawnList.spawns[i].type  = fileData[fileIdx++];
                    newScript->thenArgs.spawnList.spawns[i].id    = fileData[fileIdx++];
                    newScript->thenArgs.spawnList.spawns[i].pos.x = fileData[fileIdx++];
                    newScript->thenArgs.spawnList.spawns[i].pos.y = fileData[fileIdx++];
                }
                break;
            }
            case DESPAWN:
            {
                // [IDs]
                newScript->thenArgs.idList.numIds = fileData[fileIdx++];
                newScript->thenArgs.idList.ids
                    = heap_caps_calloc(newScript->thenArgs.idList.numIds, sizeof(uint8_t), caps);
                for (uint8_t i = 0; i < newScript->thenArgs.idList.numIds; i++)
                {
                    newScript->thenArgs.idList.ids[i] = fileData[fileIdx++];
                }
                break;
            }
            case DIALOG:
            {
                // TEXT, get the length first
                uint16_t textLen = (fileData[fileIdx + 0] << 8) | (fileData[fileIdx + 1] << 0);
                fileIdx += 2;
                // Allocate space for and copy the string
                newScript->thenArgs.text = heap_caps_calloc(textLen + 1, sizeof(char), caps);
                memcpy(newScript->thenArgs.text, &fileData[fileIdx], textLen);
                fileIdx += textLen;
                break;
            }
            case WARP:
            {
                // MAP, CELL
                newScript->thenArgs.warpDest.mapId = fileData[fileIdx++];
                newScript->thenArgs.warpDest.pos.x = fileData[fileIdx++];
                newScript->thenArgs.warpDest.pos.y = fileData[fileIdx++];
                break;
            }
            case WIN:
            {
                // No args
                break;
            }
            case CAMERA:
            {
                // [CELL]
                newScript->thenArgs.cell.x = fileData[fileIdx++];
                newScript->thenArgs.cell.y = fileData[fileIdx++];
                break;
            }
            case SHOP:
            {
                // Cost, object
                newScript->thenArgs.shop.cost = fileData[fileIdx++];
                newScript->thenArgs.shop.obj  = fileData[fileIdx++];
                break;
            }
            case GET_THING:
            {
                // Thing
                newScript->thenArgs.getThing.thing = fileData[fileIdx++];
                break;
            }
            case BGM:
            case SFX:
            {
                cnfsFileIdx_t file = CNFS_NUM_FILES;
                switch (fileData[fileIdx++])
                {
                    case SCRIPT_ADVENTURE_AWAITS:
                    {
                        file = TQM_ADVENTURE_AWAITS_MID;
                        break;
                    }
                    case SCRIPT_COMBAT:
                    {
                        file = TQM_COMBAT_MID;
                        break;
                    }
                    case SCRIPT_CRYPT:
                    {
                        file = TQM_CRYPT_MID;
                        break;
                    }
                    case SCRIPT_DORIAS_LULLABY_FIRST:
                    {
                        file = TQM_DORIAS_LULLABY_FIRST_MID;
                        break;
                    }
                    case SCRIPT_DORIAS_LULLABY_REPRISE:
                    {
                        file = TQM_DORIAS_LULLABY_REPRISE_MID;
                        break;
                    }
                    case SCRIPT_DORIAS_LULLABY_SHORT:
                    {
                        file = TQM_DORIAS_LULLABY_SHORT_MID;
                        break;
                    }
                    case SCRIPT_DORIAS_THEME:
                    {
                        file = TQM_DORIAS_THEME_MID;
                        break;
                    }
                    case SCRIPT_DREAM_1:
                    {
                        file = TQM_DREAM_1_MID;
                        break;
                    }
                    case SCRIPT_DREAM_2:
                    {
                        file = TQM_DREAM_2_MID;
                        break;
                    }
                    case SCRIPT_DREAM_3:
                    {
                        file = TQM_DREAM_3_MID;
                        break;
                    }
                    case SCRIPT_DUNGEON_CLEAR:
                    {
                        file = TQM_DUNGEON_CLEAR_MID;
                        break;
                    }
                    case SCRIPT_DUNGEON_INTRO:
                    {
                        file = TQM_DUNGEON_INTRO_MID;
                        break;
                    }
                    case SCRIPT_DUNGEON_LOOP_1:
                    {
                        file = TQM_DUNGEON_LOOP_1_MID;
                        break;
                    }
                    case SCRIPT_DUNGEON_LOOP_2:
                    {
                        file = TQM_DUNGEON_LOOP_2_MID;
                        break;
                    }
                    case SCRIPT_DUNGEON_LOOP_3:
                    {
                        file = TQM_DUNGEON_LOOP_3_MID;
                        break;
                    }
                    case SCRIPT_FAIRY_GLEN:
                    {
                        file = TQM_FAIRY_GLEN_MID;
                        break;
                    }
                    case SCRIPT_FREDWARD:
                    {
                        file = TQM_FREDWARD_MID;
                        break;
                    }
                    case SCRIPT_GAYLORDIA:
                    {
                        file = TQM_GAYLORDIA_MID;
                        break;
                    }
                    case SCRIPT_GREAT_DEJAY_TREE:
                    {
                        file = TQM_GREAT_DEJAY_TREE_MID;
                        break;
                    }
                    case SCRIPT_GREAT_FAIRIES:
                    {
                        file = TQM_GREAT_FAIRIES_MID;
                        break;
                    }
                    case SCRIPT_HANK_WADDLEDORF:
                    {
                        file = TQM_HANK_WADDLEDORF_MID;
                        break;
                    }
                    case SCRIPT_HYUT_ENCOUNTER:
                    {
                        file = TQM_HYUT_ENCOUNTER_MID;
                        break;
                    }
                    case SCRIPT_LOOT:
                    {
                        file = TQM_LOOT_MID;
                        break;
                    }
                    case SCRIPT_MAYORS_HOUSE:
                    {
                        file = TQM_MAYORS_HOUSE_MID;
                        break;
                    }
                    case SCRIPT_OVERTURE:
                    {
                        file = TQM_OVERTURE_MID;
                        break;
                    }
                    case SCRIPT_SAINTS:
                    {
                        file = TQM_SAINTS_MID;
                        break;
                    }
                    case SCRIPT_SECLUDED_FOREST:
                    {
                        file = TQM_SECLUDED_FOREST_MID;
                        break;
                    }
                    case TQM_DOOR_OPEN:
                    {
                        file = TQM_DOOR_OPEN_MID;
                        break;
                    }
                    case R_E_DAMAGE:
                    {
                        file = R_E_DAMAGE_MID;
                        break;
                    }
                    case R_E_DEAD:
                    {
                        file = R_E_DEAD_MID;
                        break;
                    }
                    case R_P_DAMAGE:
                    {
                        file = R_P_DAMAGE_MID;
                        break;
                    }
                    case R_P_ICE:
                    {
                        file = R_P_ICE_MID;
                        break;
                    }
                    case R_P_MISSILE:
                    {
                        file = R_P_MISSILE_MID;
                        break;
                    }
                    case R_P_XRAY:
                    {
                        file = R_P_XRAY_MID;
                        break;
                    }
                    case TQM_TREASURE_GET:
                    {
                        file = TQM_TREASURE_GET_MID;
                        break;
                    }
                    case R_GAME_OVER:
                    {
                        file = R_GAME_OVER_MID;
                        break;
                    }
                    case TQM_STUPEE_GET:
                    {
                        file = TQM_STUPEE_GET_MID;
                        break;
                    }
                    case TQM_HEART_GET:
                    {
                        file = TQM_HEART_GET_MID;
                        break;
                    }
                    case TQM_GEM_HIT:
                    {
                        file = TQM_GEM_HIT_MID;
                        break;
                    }
                }
                newScript->thenArgs.midi.file = file;
                break;
            }
        }

        // Add script to the list
        push(&ray->scripts[newScript->ifOp], newScript);
    }
}

/**
 * @brief Free scripts from RAM
 *
 * @param ray The entire game state
 */
void freeScripts(ray_t* ray)
{
    for (uint16_t sIdx = 0; sIdx < NUM_IF_OP_TYPES; sIdx++)
    {
        // Pop all scripts from the list
        rayScript_t* script = NULL;
        while (NULL != (script = pop(&ray->scripts[sIdx])))
        {
            freeScript(script);
        }
    }
}

/**
 * @brief Free a single script from RAM
 *
 * @param script The script to free
 */
static void freeScript(rayScript_t* script)
{
    // Free if args
    switch (script->ifOp)
    {
        case SHOOT_OBJS:
        case KILL:
        case GET:
        case TOUCH:
        {
            heap_caps_free(script->ifArgs.idList.ids);
            heap_caps_free(script->ifArgs.idList.idsTriggered);
            break;
        }
        case SHOOT_WALLS:
        case ENTER:
        {
            heap_caps_free(script->ifArgs.cellList.cells);
            heap_caps_free(script->ifArgs.cellList.cellsTriggered);
            break;
        }
        case TIME_ELAPSED:
        case HAVE_THING:
        {
            // Nothing allocated
            break;
        }
        case PLAY:
        {
            heap_caps_free(script->ifArgs.playSong.cells);
            break;
        }
        case OBJ_ENTER:
        {
            heap_caps_free(script->ifArgs.idCellList.ids);
            heap_caps_free(script->ifArgs.idCellList.cells);
            heap_caps_free(script->ifArgs.idCellList.idsOnCells);
            break;
        }
        case TURNTABLE:
        {
            heap_caps_free(script->ifArgs.turntableList.ids);
            break;
        }
        default:
        case NUM_IF_OP_TYPES:
        {
            // Not real types
            break;
        }
    }

    // Free then args
    switch (script->thenOp)
    {
        case OPEN:
        case CLOSE:
        case LOCK:
        {
            // [CELLs]
            heap_caps_free(script->thenArgs.cellList.cells);
            break;
        }
        case SPAWN:
        {
            // [SPAWNs]
            heap_caps_free(script->thenArgs.spawnList.spawns);
            break;
        }
        case DESPAWN:
        {
            // [IDs]
            heap_caps_free(script->thenArgs.idList.ids);
            break;
        }
        case DIALOG:
        {
            // TEXT, get the length first
            heap_caps_free(script->thenArgs.text);
            break;
        }
        case WARP:
        case WIN:
        case CAMERA:
        case SHOP:
        case GET_THING:
        case BGM:
        case SFX:
        {
            // Nothing allocated
            break;
        }
    }

    // Free the script
    heap_caps_free(script);
}

/**
 * @brief Check a script which is triggered by an ID
 *
 * @param ray The entire game state
 * @param scriptList The list of scripts to check
 * @param id The ID to check
 * @param portrait A portrait to draw on dialogs
 * @return true if a script executed or a step in a sequence was taken, false if it didn't
 */
static bool checkScriptId(ray_t* ray, list_t* scriptList, int32_t id, wsg_t* portrait)
{
    bool executed = false;

    // Iterate over all nodes
    node_t* currentNode = scriptList->first;
    while (currentNode != NULL)
    {
        // Get the script
        rayScript_t* script = currentNode->val;

        // Only check if the script is active
        if (script->isActive)
        {
            // Don't execute it by default
            bool shouldExecute = false;

            // Check if this is an AND or OR script
            if (OR == script->ifArgs.idList.andOr)
            {
                // OR - check if any of the IDs are triggered
                for (int32_t idx = 0; idx < script->ifArgs.idList.numIds; idx++)
                {
                    // Check if any ID matches
                    if (id == script->ifArgs.idList.ids[idx])
                    {
                        // Do the then
                        shouldExecute = true;
                        break;
                    }
                }
            }
            else
            {
                // For each id in the script list
                for (int32_t idx = 0; idx < script->ifArgs.idList.numIds; idx++)
                {
                    // If this hasn't been triggered yet
                    if (false == script->ifArgs.idList.idsTriggered[idx])
                    {
                        // Check if the id matches
                        if (id == script->ifArgs.idList.ids[idx])
                        {
                            // Mark it as triggered
                            script->ifArgs.idList.idsTriggered[idx] = true;
                            // The script didn't actually execute, but a step was taken, so let's count it
                            executed = true;
                            break;
                        }
                        else if (IN_ORDER == script->ifArgs.idList.order)
                        {
                            // Not triggered in order, clear them all
                            memset(script->ifArgs.idList.idsTriggered, false,
                                   sizeof(bool) * script->ifArgs.idList.numIds);
                            break;
                        }
                    }
                }

                // Check if all were triggered
                bool allTriggered = true;
                for (int32_t idx = 0; idx < script->ifArgs.idList.numIds; idx++)
                {
                    // Check if the ID matches
                    if (false == script->ifArgs.idList.idsTriggered[idx])
                    {
                        allTriggered = false;
                        break;
                    }
                }

                // If all IDs were triggered
                if (allTriggered)
                {
                    // Execute the script
                    shouldExecute = true;
                }
            }

            // If the script should execute
            if (shouldExecute)
            {
                // Do it
                executeScriptEvent(ray, script, portrait);
                executed = true;

                // If this script is an always script, not a one-time script
                if (ALWAYS == script->ifArgs.cellList.oneTime)
                {
                    // If the reset timer is not running after execution
                    if (0 == script->resetTimerSec)
                    {
                        // Immediately activate the script
                        script->isActive = true;
                    }
                    else
                    {
                        // Otherwise mark it inactive, and let the reset timer reactivate it
                        script->isActive = false;
                    }
                }
                else
                {
                    // This is a one-time script, so stop it, period
                    script->isActive      = false;
                    script->resetTimerSec = 0;
                }

                // Reset the triggered IDs
                memset(script->ifArgs.idList.idsTriggered, false, sizeof(bool) * script->ifArgs.idList.numIds);
            }
        }

        // Move to the next script
        currentNode = currentNode->next;
    }

    return executed;
}

/**
 * @brief Check scripts when an object is shot
 *
 * @param ray The entire game state
 * @param id The ID of the shot object
 * @param portrait A portrait to draw on dialogs
 * @return true if a script executed, false if it didn't
 */
bool checkScriptShootObjs(ray_t* ray, int32_t id, wsg_t* portrait)
{
    return checkScriptId(ray, &ray->scripts[SHOOT_OBJS], id, portrait) || checkScriptTurntables(ray, id, portrait);
}

/**
 * @brief Check scripts when an enemy is killed
 *
 * @param ray The entire game state
 * @param id The ID of the dead enemy
 * @param portrait A portrait to draw on dialogs
 * @return true if a script executed, false if it didn't
 */
bool checkScriptKill(ray_t* ray, int32_t id, wsg_t* portrait)
{
    return checkScriptId(ray, &ray->scripts[KILL], id, portrait);
}

/**
 * @brief Check scripts when an item is obtained
 *
 * @param ray The entire game state
 * @param id The ID of the item obtained
 * @param portrait A portrait to draw on dialogs
 * @return true if a script executed, false if it didn't
 */
bool checkScriptGet(ray_t* ray, int32_t id, wsg_t* portrait)
{
    return checkScriptId(ray, &ray->scripts[GET], id, portrait);
}

/**
 * @brief Check scripts when an object is touched
 *
 * @param ray The entire game state
 * @param id The ID of the object touched
 * @param portrait A portrait to draw on dialogs
 * @return true if a script executed, false if it didn't
 */
bool checkScriptTouch(ray_t* ray, int32_t id, wsg_t* portrait)
{
    return checkScriptId(ray, &ray->scripts[TOUCH], id, portrait);
}

/**
 * @brief Check a script which is triggered by a map cell
 *
 * @param ray The entire game state
 * @param scriptList The list of scripts to check
 * @param x The X coordinate of the cell
 * @param y The Y coordinate of the cell
 * @return true if a script executed, false if it didn't
 */
static bool checkScriptCell(ray_t* ray, list_t* scriptList, int32_t x, int32_t y)
{
    bool executed = false;

    // Iterate over all nodes
    node_t* currentNode = scriptList->first;
    while (currentNode != NULL)
    {
        // Get the script
        rayScript_t* script = currentNode->val;

        // Only check if the script is active
        if (script->isActive)
        {
            // Don't execute it by default
            bool shouldExecute = false;

            // Check if this is an AND or OR script
            if (OR == script->ifArgs.cellList.andOr)
            {
                // OR - check if any of the cells are triggered
                for (int32_t idx = 0; idx < script->ifArgs.cellList.numCells; idx++)
                {
                    // Check if any cell matches
                    if ((x == script->ifArgs.cellList.cells[idx].x) && (y == script->ifArgs.cellList.cells[idx].y))
                    {
                        // Do the then
                        shouldExecute = true;
                        break;
                    }
                }
            }
            else
            {
                // For each cell in the script list
                for (int32_t idx = 0; idx < script->ifArgs.cellList.numCells; idx++)
                {
                    // If this hasn't been triggered yet
                    if (false == script->ifArgs.cellList.cellsTriggered[idx])
                    {
                        // Check if the cell matches
                        if ((x == script->ifArgs.cellList.cells[idx].x) && (y == script->ifArgs.cellList.cells[idx].y))
                        {
                            // Mark it as triggered
                            script->ifArgs.cellList.cellsTriggered[idx] = true;
                            break;
                        }
                        else if (IN_ORDER == script->ifArgs.cellList.order)
                        {
                            // Not triggered in order, clear them all
                            memset(script->ifArgs.cellList.cellsTriggered, false,
                                   sizeof(bool) * script->ifArgs.cellList.numCells);
                            break;
                        }
                    }
                }

                // Check if all were triggered
                bool allTriggered = true;
                for (int32_t idx = 0; idx < script->ifArgs.cellList.numCells; idx++)
                {
                    // Check if the cell matches
                    if (false == script->ifArgs.cellList.cellsTriggered[idx])
                    {
                        allTriggered = false;
                        break;
                    }
                }

                // If all cells were triggered
                if (allTriggered)
                {
                    // Execute the script
                    shouldExecute = true;
                }
            }

            // If the script should execute
            if (shouldExecute)
            {
                // Do it
                executeScriptEvent(ray, script, ray->ps.sprite);
                executed = true;

                // If this script is an always script, not a one-time script
                if (ALWAYS == script->ifArgs.cellList.oneTime)
                {
                    // If the reset timer is not running after execution
                    if (0 == script->resetTimerSec)
                    {
                        // Immediately activate the script
                        script->isActive = true;
                    }
                    else
                    {
                        // Otherwise mark it inactive, and let the reset timer reactivate it
                        script->isActive = false;
                    }
                }
                else
                {
                    // This is a one-time script, so stop it, period
                    script->isActive      = false;
                    script->resetTimerSec = 0;
                }

                // Reset the triggered cells
                memset(script->ifArgs.cellList.cellsTriggered, false, sizeof(bool) * script->ifArgs.cellList.numCells);
            }
        }

        // Move to the next script
        currentNode = currentNode->next;
    }
    return executed;
}

/**
 * @brief Check scripts when a wall is shot
 *
 * @param ray The entire game state
 * @param x The X coordinate of the shot wall
 * @param y The Y coordinate of the shot wall
 * @return true if a script executed, false if it didn't
 */
bool checkScriptShootWall(ray_t* ray, int32_t x, int32_t y)
{
    return checkScriptCell(ray, &ray->scripts[SHOOT_WALLS], x, y);
}

/**
 * @brief Check scripts when a cell is entered
 *
 * @param ray The entire game state
 * @param x The X coordinate of the cell entered
 * @param y The Y coordinate of the cell entered
 * @return true if a script executed, false if it didn't
 */
bool checkScriptEnter(ray_t* ray, int32_t x, int32_t y)
{
    // Check if entering a cell executes a script
    if (checkScriptCell(ray, &ray->scripts[ENTER], x, y))
    {
        // Script executed!
        return true;
    }
    // If no script was executed (i.e. a cell was exited), but there is a pending spawn
    else if (ray->spawnToExecute)
    {
        // Force execute the spawn
        ray->forceExecute = true;
        executeScriptEvent(ray, ray->spawnToExecute, NULL);
        // Clear after execution
        ray->forceExecute   = false;
        ray->spawnToExecute = NULL;
        // Script executed!
        return true;
    }

    // Nothing this time
    return false;
}

/**
 * @brief Check scripts when time elapses
 *
 * @param ray The entire game state
 * @param elapsedUs The time since this function was called last, in microseconds
 * @return true if a script executed, false if it didn't
 */
bool checkScriptTime(ray_t* ray, uint32_t elapsedUs)
{
    bool executed = false;

    // Keep track of elapsed microseconds
    ray->scriptTimer += elapsedUs;
    // When a whole second elapses
    if (ray->scriptTimer >= 1000000)
    {
        // Decrement the timer, increment the seconds count
        ray->scriptTimer -= 1000000;
        ray->secondsSinceStart++;

        // Check for executions. Iterate over all nodes
        node_t* currentNode = ray->scripts[TIME_ELAPSED].first;
        while (currentNode != NULL)
        {
            // Get the script
            rayScript_t* script = currentNode->val;

            // Only check if the script is active
            if (script->isActive)
            {
                // If the time elapsed
                if (script->ifArgs.time <= ray->secondsSinceStart)
                {
                    // Do it
                    executeScriptEvent(ray, script, ray->ps.sprite);
                    executed = true;

                    // Mark it as inactive
                    script->isActive = false;
                }
            }

            // Move to the next
            currentNode = currentNode->next;
        }

        // For all script types
        for (int16_t sIdx = 0; sIdx < ARRAY_SIZE(ray->scripts); sIdx++)
        {
            // For all scripts
            currentNode = ray->scripts[sIdx].first;
            while (currentNode != NULL)
            {
                // Get the script
                rayScript_t* script = currentNode->val;

                // If there is time on the timer
                if (0 < script->resetTimerSec)
                {
                    // Decrement
                    script->resetTimerSec--;
                    // If it expired
                    if (0 == script->resetTimerSec)
                    {
                        // Reactivate the script
                        script->isActive = true;
                    }
                }

                // Move to the next
                currentNode = currentNode->next;
            }
        }
    }
    return executed;
}

/**
 * @brief Check scripts when a song is played
 *
 * @param ray The entire game state
 * @param x The X cell location where the song was played
 * @param y The Y cell location where the song was played
 * @param song The song that was played
 * @param dryRun true to not execute the script, no matter what
 * @return true if a script executed, false if it didn't
 */
bool checkScriptSong(ray_t* ray, int32_t x, int32_t y, songType_t song, bool dryRun, wsg_t* portrait)
{
    bool executed = false;
    // Iterate over all nodes
    node_t* currentNode = ray->scripts[PLAY].first;
    while (currentNode != NULL)
    {
        // Get the script
        rayScript_t* script = currentNode->val;

        // Only check if the script is active
        if (script->isActive)
        {
            // Check if the song matches
            if (song == script->ifArgs.playSong.song)
            {
                // Check if bounds are given and it's in bounds
                if (((2 == script->ifArgs.playSong.numCells)
                     && (script->ifArgs.playSong.cells[0].x <= x && x <= script->ifArgs.playSong.cells[1].x
                         && script->ifArgs.playSong.cells[0].y <= y && y <= script->ifArgs.playSong.cells[1].y))
                    || (2 != script->ifArgs.playSong.numCells))
                {
                    executed = true;
                    if (!dryRun)
                    {
                        // In bounds or no bounds given
                        executeScriptEvent(ray, script, portrait);
                    }
                }
            }
        }

        currentNode = currentNode->next;
    }
    return executed;
}

/**
 * @brief Check scripts when an object moves into or out of a cell
 *
 * @param ray The entire game state
 * @param id The ID to check
 * @param x The X coordinate of the cell
 * @param y The Y coordinate of the cell
 * @param portrait A portrait to draw on dialogs
 * @return true if a script executed, false if it didn't
 */
bool checkScriptObjEnter(ray_t* ray, int32_t id, int32_t x, int32_t y, wsg_t* portrait)
{
    bool executed = false;
    // Iterate over all nodes
    node_t* currentNode = ray->scripts[OBJ_ENTER].first;
    while (currentNode != NULL)
    {
        // Get the script
        rayScript_t* script = currentNode->val;

        // Only check if the script is active
        if (script->isActive)
        {
            // Check if the ID of the object is valid for this script
            bool idFound = false;
            for (uint8_t iIdx = 0; iIdx < script->ifArgs.idCellList.numIds; iIdx++)
            {
                if (id == script->ifArgs.idCellList.ids[iIdx])
                {
                    idFound = true;
                    break;
                }
            }

            if (idFound)
            {
                // Clear any instance of this ID first
                for (uint8_t cIdx = 0; cIdx < script->ifArgs.idCellList.numCells; cIdx++)
                {
                    if (id == script->ifArgs.idCellList.idsOnCells[cIdx])
                    {
                        script->ifArgs.idCellList.idsOnCells[cIdx] = 0;
                        break;
                    }
                }

                // Set any instance of this ID next
                for (uint8_t cIdx = 0; cIdx < script->ifArgs.idCellList.numCells; cIdx++)
                {
                    if ((x == script->ifArgs.idCellList.cells[cIdx].x) && //
                        (y == script->ifArgs.idCellList.cells[cIdx].y))
                    {
                        script->ifArgs.idCellList.idsOnCells[cIdx] = id;
                        break;
                    }
                }

                // Check if all cells have valid IDs
                bool allCellsValid = true;
                for (uint8_t iIdx = 0; iIdx < script->ifArgs.idCellList.numCells; iIdx++)
                {
                    if (0 == script->ifArgs.idCellList.idsOnCells[iIdx])
                    {
                        allCellsValid = false;
                        break;
                    }
                }

                if (allCellsValid)
                {
                    // Execute the script if all cells have objects with valid IDs on them
                    executeScriptEvent(ray, script, portrait);
                    executed = true;

                    if (ONCE == script->ifArgs.idCellList.oneTime)
                    {
                        script->isActive      = false;
                        script->resetTimerSec = 0;
                    }
                }
            }
        }

        // Iterate
        currentNode = currentNode->next;
    }
    return executed;
}

/**
 * @brief Check scripts when entering a map and having a thing
 *
 * @param ray The entire game state
 * @param thing The thing the player has
 * @param portrait A portrait to draw on dialogs
 * @return true if a script executed, false if it didn't
 */
bool checkScriptHaveThing(ray_t* ray, thing_t thing, wsg_t* portrait)
{
    bool executed = false;
    // Iterate over all nodes
    node_t* currentNode = ray->scripts[HAVE_THING].first;
    while (currentNode != NULL)
    {
        // Get the script
        rayScript_t* script = currentNode->val;

        // Only check if the script is active
        if (script->isActive)
        {
            if (script->ifArgs.haveThing.thing == thing)
            {
                executeScriptEvent(ray, script, portrait);
                executed = true;
            }
        }
        currentNode = currentNode->next;
    }
    return executed;
}

/**
 * @brief Check scripts when an object is shot, but don't execute it immediately.
 * Instead, start a turntable minigame and execute the script if successful.
 *
 * @param ray The entire game state
 * @param id The ID of the shot object
 * @param portrait A portrait to draw on dialogs
 * @return true if a minigame started, false if it didn't
 */
bool checkScriptTurntables(ray_t* ray, uint32_t id, wsg_t* portrait)
{
    // Make sure the player has turntables first
    if (false == ray->p.i.haveTurntables)
    {
        return false;
    }

    // Iterate over all nodes
    node_t* currentNode = ray->scripts[TURNTABLE].first;
    while (currentNode != NULL)
    {
        // Get the script
        rayScript_t* script = currentNode->val;

        // Only check if the script is active
        if (script->isActive)
        {
            // For each ID
            for (int32_t idx = 0; idx < script->ifArgs.turntableList.numIds; idx++)
            {
                // Check if the ID matches
                if (id == script->ifArgs.turntableList.ids[idx])
                {
                    // Switch to the turntable minigame. This clears state
                    raySwitchToScreen(RAY_TURNTABLE);
                    // Save the script to execute after the game. This must be done after switching the screen
                    ray->ts.turntableScript = script;
                    return true;
                }
            }
        }

        // Iterate
        currentNode = currentNode->next;
    }

    return false;
}

/**
 * @brief Execute a script when it has been triggered
 *
 * @param ray The entire game state
 * @param script The script which should be executed
 * @param portrait A portrait to draw on dialogs
 */
void executeScriptEvent(ray_t* ray, rayScript_t* script, wsg_t* portrait)
{
    switch (script->thenOp)
    {
        case OPEN:
        {
            // For each cell
            for (int cIdx = 0; cIdx < script->thenArgs.cellList.numCells; cIdx++)
            {
                int32_t x = script->thenArgs.cellList.cells[cIdx].x;
                int32_t y = script->thenArgs.cellList.cells[cIdx].y;
                // Start opening the door
                raySetDoorState(ray, x, y, true, true, 0 == cIdx);
            }
            break;
        }
        case CLOSE:
        case LOCK:
        {
            for (int cIdx = 0; cIdx < script->thenArgs.cellList.numCells; cIdx++)
            {
                int32_t x = script->thenArgs.cellList.cells[cIdx].x;
                int32_t y = script->thenArgs.cellList.cells[cIdx].y;
                // Start closing the door
                raySetDoorState(ray, x, y, false, false, false);

                if (LOCK == script->thenOp)
                {
                    rayMapCell_t* cell = &ray->map.tiles[x][y];
                    cell->doorType     = BG_DOOR_SCRIPT_LOCKED;

                    // If the door is already closed
                    if (TO_FX(0) == cell->doorOpen)
                    {
                        // Immediately change the type too
                        cell->type = BG_DOOR_SCRIPT_LOCKED;
                    }
                }
            }
            break;
        }
        case SPAWN:
        {
            // Start timer to not re-trigger immediately
            // script->resetTimerSec = 90;

            // If the player is in a dungeon
            if (6 <= ray->p.mapId && ray->p.mapId <= 9)
            {
                bool shouldDeleteEnemies = false;
                bool doriaSpawn          = false;
                // Look at all the things this script spawns
                for (int32_t sIdx = 0; sIdx < script->thenArgs.spawnList.numSpawns; sIdx++)
                {
                    if (OBJ_ENEMY_NPC_DORIA == script->thenArgs.spawnList.spawns[sIdx].type)
                    {
                        doriaSpawn = true;
                    }
                    // If an enemy is spawned
                    else if (CELL_IS_TYPE(script->thenArgs.spawnList.spawns[sIdx].type, (OBJ | ENEMY)))
                    {
                        // Delete other enemies first
                        shouldDeleteEnemies = true;
                    }
                }

                // If this is an enter->spawn script and execution isn't being forced
                if (!doriaSpawn && !ray->forceExecute && ENTER == script->ifOp)
                {
                    // Save this to execute when you leave the cell
                    ray->spawnToExecute = script;
                    // Don't execute it yet!
                    break;
                }
                else
                {
                    // If enemies should be deleted
                    if (shouldDeleteEnemies)
                    {
                        // Clear out the list
                        while (ray->enemies.length)
                        {
                            rayEnemy_t* enemy = pop(&ray->enemies);
                            if (enemy->state)
                            {
                                heap_caps_free(enemy->state);
                            }
                            heap_caps_free(enemy);
                        }

                        // Clear out bullets too
                        memset(&ray->bullets, 0, sizeof(ray->bullets));
                        for (uint16_t objIdx = 0; objIdx < MAX_RAY_BULLETS; objIdx++)
                        {
                            ray->bullets[objIdx].c.id = -1;
                        }
                    }
                }
            }

            // Then create objects
            for (int32_t sIdx = 0; sIdx < script->thenArgs.spawnList.numSpawns; sIdx++)
            {
                // Get the type
                rayMapCellType_t type = script->thenArgs.spawnList.spawns[sIdx].type;
                int32_t id            = script->thenArgs.spawnList.spawns[sIdx].id;
                int32_t x             = script->thenArgs.spawnList.spawns[sIdx].pos.x;
                int32_t y             = script->thenArgs.spawnList.spawns[sIdx].pos.y;

                // Create based on the type
                if (ENEMY == (type & 0x60))
                {
                    bool enemyExists = false;

                    // Iterate over all nodes to check if this enemy already exists
                    node_t* currentNode = ray->enemies.first;
                    while (currentNode != NULL)
                    {
                        // If the ID matches
                        if (id == ((rayEnemy_t*)currentNode->val)->c.id)
                        {
                            enemyExists = true;
                            break;
                        }
                        else
                        {
                            // Iterate to the next
                            currentNode = currentNode->next;
                        }
                    }

                    if (!enemyExists)
                    {
                        rayCreateEnemy(ray, type, id, TO_FX(x) + TO_FX_FRAC(1, 2), TO_FX(y) + TO_FX_FRAC(1, 2));
                    }
                }
                else if (ITEM == (type & 0x60))
                {
                    bool itemExists = false;

                    // Iterate over all nodes to check if this enemy already exists
                    node_t* currentNode = ray->items.first;
                    while (currentNode != NULL)
                    {
                        // If the ID matches
                        if (id == ((rayObjCommon_t*)currentNode->val)->id)
                        {
                            itemExists = true;
                            break;
                        }
                        else
                        {
                            // Iterate to the next
                            currentNode = currentNode->next;
                        }
                    }

                    // Don't spawn permanent items if they're already in the inventory
                    bool itemInInventory = ((type == OBJ_ITEM_EWI && ray->p.i.haveEwiOfTime) ||              //
                                            (type == OBJ_ITEM_BOMB && ray->p.i.haveBombs) ||                 //
                                            (type == OBJ_ITEM_BOOTS && ray->p.i.haveJumpBoots) ||            //
                                            (type == OBJ_ITEM_SHIELD && ray->p.i.haveShield) ||              //
                                            (type == OBJ_ITEM_BOW && ray->p.i.haveBow) ||                    //
                                            (type == OBJ_ITEM_BOOMERANG && ray->p.i.haveBoomerang) ||        //
                                            (type == OBJ_ITEM_TURNTABLES && ray->p.i.haveTurntables) ||      //
                                            (type == OBJ_ITEM_LULLABY_D1 && ray->p.i.haveDoriasLullabyD1) || //
                                            (type == OBJ_ITEM_LULLABY_D3 && ray->p.i.haveDoriasLullabyD3));

                    // Check previous pickups too
                    for (int idx = 0; idx < ARRAY_SIZE(ray->p.i.items); idx++)
                    {
                        invItem_t* item = &ray->p.i.items[idx];
                        if (item->occupied &&              //
                            item->mapId == ray->p.mapId && //
                            item->objId == id)
                        {
                            // Item was already obtained
                            itemInInventory = true;
                            break;
                        }
                    }

                    if (!itemExists && !itemInInventory)
                    {
                        rayCreateCommonObj(ray, type, id, TO_FX(x) + TO_FX_FRAC(1, 2), TO_FX(y) + TO_FX_FRAC(1, 2));
                    }
                }
                else if (SCENERY == (type & 0x60))
                {
                    bool sceneryExists = false;

                    // Iterate over all nodes to check if this enemy already exists
                    node_t* currentNode = ray->scenery.first;
                    while (currentNode != NULL)
                    {
                        // If the ID matches
                        if (id == ((rayObjCommon_t*)currentNode->val)->id)
                        {
                            sceneryExists = true;
                            break;
                        }
                        else
                        {
                            // Iterate to the next
                            currentNode = currentNode->next;
                        }
                    }

                    if (!sceneryExists)
                    {
                        rayCreateCommonObj(ray, type, id, TO_FX(x) + TO_FX_FRAC(1, 2), TO_FX(y) + TO_FX_FRAC(1, 2));
                    }
                }
            }
            break;
        }
        case DESPAWN:
        {
            // For each ID
            for (int32_t dIdx = 0; dIdx < script->thenArgs.idList.numIds; dIdx++)
            {
                // Get the ID
                int32_t id = script->thenArgs.idList.ids[dIdx];
                // Iterate over enemies, items, and scenery
                list_t* lists[] = {&ray->enemies, &ray->items, &ray->scenery};
                for (int32_t lIdx = 0; lIdx < ARRAY_SIZE(lists); lIdx++)
                {
                    list_t* list = lists[lIdx];

                    // Iterate over all nodes
                    node_t* currentNode = list->first;
                    while (currentNode != NULL)
                    {
                        // If the ID matches
                        if (id == ((rayObjCommon_t*)currentNode->val)->id)
                        {
                            // Save the node for removal
                            node_t* oldNode = currentNode;
                            // Iterate to the next
                            currentNode = currentNode->next;
                            // Remove the node that was iterated past
                            if (&ray->enemies == list)
                            {
                                rayEnemy_t* enemy = oldNode->val;
                                if (enemy->state)
                                {
                                    heap_caps_free(enemy->state);
                                }
                            }
                            heap_caps_free(oldNode->val);
                            removeEntry(list, oldNode);
                        }
                        else
                        {
                            // Iterate to the next
                            currentNode = currentNode->next;
                        }
                    }
                }
            }
            break;
        }
        case DIALOG:
        {
            rayMapCellType_t type = EMPTY;
            if (getTexByType(ray, OBJ_SCENERY_SIGNPOST) == portrait)
            {
                type = OBJ_SCENERY_SIGNPOST;
            }
            rayShowCutscene(ray, type, script->thenArgs.text);
            break;
        }
        case WARP:
        {
            if (ray->p.mapId == script->thenArgs.warpDest.mapId)
            {
                // Warp within the map
                ray->p.posX = ADD_FX(TO_FX(script->thenArgs.warpDest.pos.x), TO_FX_FRAC(1, 2));
                ray->p.posY = ADD_FX(TO_FX(script->thenArgs.warpDest.pos.y), TO_FX_FRAC(1, 2));

                // Assume the warp target is safe
                ray->ps.lastGoodCell.x = FROM_FX(ray->p.posX);
                ray->ps.lastGoodCell.y = FROM_FX(ray->p.posY);
            }
            else
            {
                // Warp to another map
                // Save parameters because scripts will be freed in the process
                setWarpDestination(ray, script->thenArgs.warpDest.mapId, script->thenArgs.warpDest.pos.x,
                                   script->thenArgs.warpDest.pos.y);
            }
            break;
        }
        case WIN:
        {
            // Unlock zip on the menu
            writeNvs32(TOMIS_QUEST_FINISHED, 1);
            // Jump to credits! This is either immediate or after the aforementioned dialog
            ray->shouldShowCredits = true;
            break;
        }
        case CAMERA:
        {
            // Always set the target
            ray->p.cameraTarget.x = (CELL_SIZE * script->thenArgs.cell.x);
            ray->p.cameraTarget.y = (CELL_SIZE * (script->thenArgs.cell.y));

            // Mark the new screen as visited when the camera target moves
            markScreenVisited(ray);

            // Also set the actual camera if it's not scripted yet
            if (false == ray->p.cameraScripted)
            {
                ray->camera = ray->p.cameraTarget;

                // Mark the camera as scripted so it won't follow the player
                ray->p.cameraScripted = true;
            }

            break;
        }
        case SHOP:
        {
            rayShowShopDialog(ray, portrait, script->thenArgs.shop.cost, script->thenArgs.shop.obj);
            break;
        }
        case GET_THING:
        {
            bool shouldSave = false;
            switch (script->thenArgs.getThing.thing)
            {
                case MAYOR_HOUSE_TRIGGER:
                {
                    if (false == ray->p.i.haveMayorHouseTrigger)
                    {
                        ray->p.i.haveMayorHouseTrigger = true;
                        shouldSave                     = true;
                    }
                    break;
                }
            }

            if (shouldSave)
            {
                raySaveGame(ray);
            }
            break;
        }
        case BGM:
        {
            raySwapMapBgm(ray, script->thenArgs.midi.file);
            break;
        }
        case SFX:
        {
            midiFile_t* sfx = NULL;
            switch (script->thenArgs.midi.file)
            {
                case TQM_DOOR_OPEN_MID:
                {
                    sfx = &ray->sfx_door_open;
                    break;
                }
                case R_E_DAMAGE_MID:
                {
                    sfx = &ray->sfx_e_damage;
                    break;
                }
                case R_E_DEAD_MID:
                {
                    sfx = &ray->sfx_e_dead;
                    break;
                }
                case R_P_DAMAGE_MID:
                {
                    sfx = &ray->sfx_p_damage;
                    break;
                }
                case R_P_ICE_MID:
                {
                    sfx = &ray->sfx_p_arrow;
                    break;
                }
                case R_P_MISSILE_MID:
                {
                    sfx = &ray->sfx_p_bomb;
                    break;
                }
                case R_P_XRAY_MID:
                {
                    sfx = &ray->sfx_p_boomerang;
                    break;
                }
                case TQM_TREASURE_GET_MID:
                {
                    sfx = &ray->sfx_item_get;
                    break;
                }
                case R_GAME_OVER_MID:
                {
                    sfx = &ray->sfx_game_over;
                    break;
                }
                case TQM_STUPEE_GET_MID:
                {
                    sfx = &ray->sfx_stupee;
                    break;
                }
                case TQM_HEART_GET_MID:
                {
                    sfx = &ray->sfx_heart;
                    break;
                }
                case TQM_GEM_HIT_MID:
                {
                    sfx = &ray->sfx_gem_hit;
                    break;
                }
                default:
                {
                    return;
                }
            }

            if (NULL != sfx)
            {
                // Play SFX
                globalMidiPlayerPlaySong(sfx, MIDI_SFX);
            }
            break;
        }
    }
}
